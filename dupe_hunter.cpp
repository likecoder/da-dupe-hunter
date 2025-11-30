#include <iostream>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <functional>

namespace fs = std::filesystem;

// 计算文件哈希值的函数（使用C++标准库）
std::size_t calculate_hash(const fs::path& file_path, size_t read_size = 0) {
    std::hash<std::string> hasher;
    std::size_t hash_value = 0;
    std::vector<char> buffer(4096);
    size_t bytes_read_total = 0;

    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("无法打开文件: " + file_path.string());
    }

    while (file.read(buffer.data(), buffer.size())) {
        size_t bytes_read = file.gcount();
        
        if (read_size > 0) {
            if (bytes_read_total + bytes_read > read_size) {
                bytes_read = read_size - bytes_read_total;
            }
            hash_value ^= hasher(std::string(buffer.data(), bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
            bytes_read_total += bytes_read;
            
            if (bytes_read_total >= read_size) {
                break;
            }
        } else {
            hash_value ^= hasher(std::string(buffer.data(), bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        }
    }

    // 处理最后一次读取
    if (file.gcount() > 0) {
        size_t bytes_read = file.gcount();
        
        if (read_size > 0 && bytes_read_total < read_size) {
            if (bytes_read_total + bytes_read > read_size) {
                bytes_read = read_size - bytes_read_total;
            }
            hash_value ^= hasher(std::string(buffer.data(), bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        } else if (read_size == 0) {
            hash_value ^= hasher(std::string(buffer.data(), bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        }
    }

    return hash_value;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "用法: " << argv[0] << " <文件夹路径>" << std::endl;
        return 1;
    }

    fs::path root_path(argv[1]);
    if (!fs::exists(root_path) || !fs::is_directory(root_path)) {
        std::cerr << "错误: 无效的文件夹路径" << std::endl;
        return 1;
    }

    // 第一步: 递归扫描目录，收集所有常规文件
    std::unordered_map<uintmax_t, std::vector<fs::path>> files_by_size;

    try {
        for (const auto& entry : fs::recursive_directory_iterator(root_path)) {
            try {
                if (fs::is_regular_file(entry)) {
                    uintmax_t file_size = fs::file_size(entry);
                    files_by_size[file_size].push_back(entry.path());
                }
            } catch (const fs::filesystem_error& e) {
                // 捕获并处理文件操作异常（如权限被拒绝）
                std::cerr << "警告: 无法访问文件 " << entry.path() << ": " << e.what() << std::endl;
            }
        }
    } catch (const fs::filesystem_error& e) {
        // 捕获并处理目录遍历异常
        std::cerr << "错误: 无法遍历目录 " << root_path << ": " << e.what() << std::endl;
        return 1;
    }

    // 第二步: 基于文件大小筛选，剔除大小独一无二的文件
    std::vector<std::vector<fs::path>> size_matched_groups;
    for (auto& pair : files_by_size) {
        if (pair.second.size() > 1) {
            size_matched_groups.push_back(std::move(pair.second));
        }
    }

    // 第三步: 基于文件头部哈希值快速筛选
    std::vector<std::vector<fs::path>> header_matched_groups;
    const size_t header_size = 4096; // 读取文件开头的4KB数据

    for (auto& group : size_matched_groups) {
        std::unordered_map<std::size_t, std::vector<fs::path>> files_by_header_hash;

        for (const auto& file_path : group) {
            try {
                std::size_t header_hash = calculate_hash(file_path, header_size);
                files_by_header_hash[header_hash].push_back(file_path);
            } catch (const std::runtime_error& e) {
                std::cerr << "警告: 无法计算文件头部哈希 " << file_path << ": " << e.what() << std::endl;
            }
        }

        for (auto& pair : files_by_header_hash) {
            if (pair.second.size() > 1) {
                header_matched_groups.push_back(std::move(pair.second));
            }
        }
    }

    // 第四步: 基于文件全量内容哈希值精准比对
    std::unordered_map<std::size_t, std::vector<fs::path>> duplicate_files_by_hash;

    for (auto& group : header_matched_groups) {
        for (const auto& file_path : group) {
            try {
                std::size_t full_hash = calculate_hash(file_path);
                duplicate_files_by_hash[full_hash].push_back(file_path);
            } catch (const std::runtime_error& e) {
                std::cerr << "警告: 无法计算文件全量哈希 " << file_path << ": " << e.what() << std::endl;
            }
        }
    }

    // 第五步: 展示结果
    if (duplicate_files_by_hash.empty()) {
        std::cout << "未找到重复文件" << std::endl;
    } else {
        std::cout << "找到 " << duplicate_files_by_hash.size() << " 组重复文件:" << std::endl;
        std::cout << "========================================" << std::endl;

        int group_index = 1;
        for (auto& pair : duplicate_files_by_hash) {
            const auto& file_group = pair.second;
            if (file_group.size() > 1) {
                std::cout << "组 " << group_index << ":" << std::endl;
                std::cout << "哈希值: " << pair.first << std::endl;
                std::cout << "文件大小: " << fs::file_size(file_group[0]) << " 字节" << std::endl;
                std::cout << "文件列表:" << std::endl;

                for (const auto& file_path : file_group) {
                    std::cout << "  - " << file_path << std::endl;
                }

                std::cout << "========================================" << std::endl;
                group_index++;
            }
        }
    }

    return 0;
}

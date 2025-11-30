#include <iostream>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <stdexcept>
#include <functional>
#include <sstream>

namespace fs = std::filesystem;

// 计算文件的哈希值
std::string calculate_hash(const fs::path& file_path, size_t max_bytes = 0) {
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件: " + file_path.string());
    }

    std::hash<std::string> hasher;
    size_t hash_value = 0;
    std::string buffer;
    buffer.resize(8192);
    size_t bytes_read = 0;
    size_t total_read = 0;

    while (file.read(buffer.data(), buffer.size())) {
        bytes_read = file.gcount();
        hash_value ^= hasher(buffer.substr(0, bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        total_read += bytes_read;
        if (max_bytes > 0 && total_read >= max_bytes) {
            break;
        }
    }

    // 处理最后一次读取
    if (file.gcount() > 0) {
        bytes_read = file.gcount();
        hash_value ^= hasher(buffer.substr(0, bytes_read)) + 0x9e3779b9 + (hash_value << 6) + (hash_value >> 2);
        total_read += bytes_read;
    }

    std::stringstream ss;
    ss << std::hex << std::setw(16) << std::setfill('0') << hash_value;

    return ss.str();
}

// 递归扫描目录，收集所有常规文件
std::vector<fs::path> scan_directory(const fs::path& directory) {
    std::vector<fs::path> files;

    try {
        for (const auto& entry : fs::recursive_directory_iterator(directory)) {
            try {
                if (entry.is_regular_file() && !entry.is_symlink()) {
                    files.push_back(entry.path());
                }
            } catch (const fs::filesystem_error& e) {
                std::cerr << "警告: 无法访问文件 " << entry.path() << ": " << e.what() << std::endl;
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "错误: 无法访问目录 " << directory << ": " << e.what() << std::endl;
        throw;
    }

    return files;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "用法: " << argv[0] << " <目录路径>" << std::endl;
        return 1;
    }

    fs::path directory(argv[1]);
    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        std::cerr << "错误: 无效的目录路径 " << directory << std::endl;
        return 1;
    }

    std::cout << "正在扫描目录: " << directory << std::endl;

    // 第一步: 扫描目录，收集所有常规文件
    std::vector<fs::path> files;
    try {
        files = scan_directory(directory);
    } catch (const std::exception& e) {
        std::cerr << "错误: 扫描目录失败: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "找到 " << files.size() << " 个文件" << std::endl;

    // 第二步: 按文件大小分组
    std::unordered_map<uintmax_t, std::vector<fs::path>> size_groups;
    for (const auto& file : files) {
        try {
            uintmax_t file_size = fs::file_size(file);
            size_groups[file_size].push_back(file);
        } catch (const fs::filesystem_error& e) {
            std::cerr << "警告: 无法获取文件大小 " << file << ": " << e.what() << std::endl;
        }
    }

    // 移除只有一个文件的组
    auto it = size_groups.begin();
    while (it != size_groups.end()) {
        if (it->second.size() < 2) {
            it = size_groups.erase(it);
        } else {
            ++it;
        }
    }

    std::cout << "按大小筛选后剩余 " << size_groups.size() << " 组可能重复的文件" << std::endl;

    // 第三步: 按文件头部哈希分组
    const size_t header_size = 4096; // 读取文件开头4KB计算哈希
    std::unordered_map<std::string, std::vector<fs::path>> header_hash_groups;

    for (const auto& [size, group_files] : size_groups) {
        std::unordered_map<std::string, std::vector<fs::path>> temp_groups;
        for (const auto& file : group_files) {
            try {
                std::string hash = calculate_hash(file, header_size);
                temp_groups[hash].push_back(file);
            } catch (const std::exception& e) {
                std::cerr << "警告: 无法计算文件头部哈希 " << file << ": " << e.what() << std::endl;
            }
        }

        // 将有多个文件的组添加到头部哈希组
        for (const auto& [hash, temp_files] : temp_groups) {
            if (temp_files.size() >= 2) {
                header_hash_groups[hash] = temp_files;
            }
        }
    }

    std::cout << "按头部哈希筛选后剩余 " << header_hash_groups.size() << " 组可能重复的文件" << std::endl;

    // 第四步: 按完整文件哈希分组
    std::unordered_map<std::string, std::vector<fs::path>> full_hash_groups;

    for (const auto& [header_hash, group_files] : header_hash_groups) {
        std::unordered_map<std::string, std::vector<fs::path>> temp_groups;
        for (const auto& file : group_files) {
            try {
                std::string hash = calculate_hash(file);
                temp_groups[hash].push_back(file);
            } catch (const std::exception& e) {
                std::cerr << "警告: 无法计算文件完整哈希 " << file << ": " << e.what() << std::endl;
            }
        }

        // 将有多个文件的组添加到完整哈希组
        for (const auto& [hash, temp_files] : temp_groups) {
            if (temp_files.size() >= 2) {
                full_hash_groups[hash] = temp_files;
            }
        }
    }

    std::cout << "找到 " << full_hash_groups.size() << " 组重复文件" << std::endl;

    // 第五步: 输出结果
    if (full_hash_groups.empty()) {
        std::cout << "未发现重复文件" << std::endl;
        return 0;
    }

    std::cout << "\n==================== 重复文件列表 ====================\n" << std::endl;

    int group_number = 1;
    for (const auto& [hash, group_files] : full_hash_groups) {
        std::cout << "组 " << group_number << ":" << std::endl;
        std::cout << "  哈希值: " << hash << std::endl;
        try {
            uintmax_t file_size = fs::file_size(group_files[0]);
            std::cout << "  文件大小: " << file_size << " 字节" << std::endl;
        } catch (const fs::filesystem_error& e) {
            std::cout << "  文件大小: 无法获取" << std::endl;
        }
        std::cout << "  文件列表:" << std::endl;
        for (const auto& file : group_files) {
            std::cout << "    " << file << std::endl;
        }
        std::cout << std::endl;
        ++group_number;
    }

    return 0;
}
#include <iostream>
#include <filesystem>
#include <vector>
#include <unordered_map>
#include <string>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <functional>

namespace fs = std::filesystem;
using namespace std;

// 计算字符串的哈希值，用于文件头部快速比较
size_t calculateStringHash(const string& str) {
    hash<string> hasher;
    return hasher(str);
}

// 计算文件头部哈希值
string calculateFileHeaderHash(const string& filePath, size_t headerSize = 4096) {
    try {
        ifstream file(filePath, ios::binary);
        if (!file) {
            return "";
        }

        uintmax_t fileSize = fs::file_size(filePath);
        vector<char> buffer(min(static_cast<uintmax_t>(headerSize), fileSize));
        file.read(buffer.data(), buffer.size());
        file.close();

        // 使用字符串形式返回头部数据，便于后续处理
        return string(buffer.begin(), buffer.end());
    } catch (const exception& e) {
        cerr << "计算文件头部哈希时发生异常: " << e.what() << endl;
        return "";
    }
}

// 简化版的文件哈希计算函数，使用标准库
string calculateFileHash(const string& filePath) {
    try {
        ifstream file(filePath, ios::binary);
        if (!file) {
            return "";
        }

        // 使用组合哈希算法
        hash<string> hasher;
        size_t hashValue = 0;
        const size_t bufferSize = 8192;
        vector<char> buffer(bufferSize);
        
        while (file.good()) {
            file.read(buffer.data(), buffer.size());
            size_t bytesRead = file.gcount();
            if (bytesRead > 0) {
                // 更新哈希值，结合当前块的哈希和位置信息
                string chunk(buffer.begin(), buffer.begin() + bytesRead);
                hashValue ^= hasher(chunk) + 0x9e3779b9 + (hashValue << 6) + (hashValue >> 2);
            }
        }
        file.close();

        // 将哈希值转换为十六进制字符串
        stringstream ss;
        ss << hex << setw(16) << setfill('0') << hashValue;
        return ss.str();
    } catch (const exception& e) {
        cerr << "计算文件哈希时发生异常: " << e.what() << endl;
        return "";
    }
}

// 递归扫描目录
void scanDirectory(const fs::path& path, unordered_map<uintmax_t, vector<string>>& filesBySize) {
    try {
        if (!fs::exists(path)) {
            cerr << "路径不存在: " << path << endl;
            return;
        }

        if (!fs::is_directory(path)) {
            cerr << "指定的路径不是一个目录: " << path << endl;
            return;
        }

        for (const auto& entry : fs::recursive_directory_iterator(path)) {
            try {
                if (fs::is_regular_file(entry)) {
                    uintmax_t fileSize = fs::file_size(entry);
                    filesBySize[fileSize].push_back(entry.path().string());
                }
            } catch (const fs::filesystem_error& e) {
                cerr << "访问文件时出错: " << entry.path() << ", 错误: " << e.what() << endl;
                continue;
            }
        }
    } catch (const fs::filesystem_error& e) {
        cerr << "扫描目录时出错: " << path << ", 错误: " << e.what() << endl;
    }
}

// 按文件大小进行初级筛选
void filterBySize(unordered_map<uintmax_t, vector<string>>& filesBySize) {
    auto it = filesBySize.begin();
    while (it != filesBySize.end()) {
        if (it->second.size() < 2) {
            it = filesBySize.erase(it);
        } else {
            ++it;
        }
    }
}

// 按文件头部哈希进行二级筛选
void filterByHeaderHash(unordered_map<uintmax_t, vector<string>>& filesBySize,
                       unordered_map<size_t, unordered_map<uintmax_t, vector<string>>>& filesByHeaderHash) {
    for (const auto& [size, paths] : filesBySize) {
        unordered_map<size_t, vector<string>> headerHashMap;
        
        for (const auto& path : paths) {
            try {
                string headerData = calculateFileHeaderHash(path);
                if (!headerData.empty()) {
                    size_t headerHashValue = calculateStringHash(headerData);
                    headerHashMap[headerHashValue].push_back(path);
                }
            } catch (const exception& e) {
                cerr << "计算文件头部哈希时出错: " << path << ", 错误: " << e.what() << endl;
                continue;
            }
        }
        
        // 只保留有重复头部哈希的文件组
        for (const auto& [hash, hashPaths] : headerHashMap) {
            if (hashPaths.size() >= 2) {
                filesByHeaderHash[hash][size] = hashPaths;
            }
        }
    }
}

// 按完整文件哈希进行最终筛选
void finalFilterByFullHash(unordered_map<size_t, unordered_map<uintmax_t, vector<string>>>& filesByHeaderHash,
                          unordered_map<string, unordered_map<uintmax_t, vector<string>>>& duplicateFiles) {
    for (const auto& [headerHash, sizeMap] : filesByHeaderHash) {
        for (const auto& [size, paths] : sizeMap) {
            unordered_map<string, vector<string>> fullHashMap;
            
            for (const auto& path : paths) {
                try {
                    string fullHash = calculateFileHash(path);
                    if (!fullHash.empty()) {
                        fullHashMap[fullHash].push_back(path);
                    }
                } catch (const exception& e) {
                    cerr << "计算文件完整哈希时出错: " << path << ", 错误: " << e.what() << endl;
                    continue;
                }
            }
            
            // 只保留重复文件
            for (const auto& [fullHash, fullHashPaths] : fullHashMap) {
                if (fullHashPaths.size() >= 2) {
                    duplicateFiles[fullHash][size] = fullHashPaths;
                }
            }
        }
    }
}

// 显示程序帮助信息
void showHelp() {
    cout << "重复文件查找工具 (Duplicate File Hunter)" << endl;
    cout << "=====================================" << endl;
    cout << "功能: 扫描指定目录，查找并列出所有重复文件" << endl;
    cout << endl;
    cout << "使用方法:" << endl;
    cout << "  方法 1: 交互式输入" << endl;
    cout << "          dupe_hunter.exe" << endl;
    cout << "          然后根据提示输入目录路径" << endl;
    cout << "  方法 2: 命令行参数" << endl;
    cout << "          dupe_hunter.exe <目录路径>" << endl;
    cout << "  方法 3: 显示帮助信息" << endl;
    cout << "          dupe_hunter.exe --help" << endl;
    cout << "          dupe_hunter.exe -h" << endl;
    cout << endl;
    cout << "参数说明:" << endl;
    cout << "  <目录路径>    要扫描的文件夹路径，可以是绝对路径或相对路径" << endl;
    cout << "  --help, -h    显示此帮助信息" << endl;
    cout << endl;
    cout << "示例:" << endl;
    cout << "  dupe_hunter.exe D:\\Documents" << endl;
    cout << "  dupe_hunter.exe ..\\test_folder" << endl;
    cout << "=====================================" << endl;
}

// 解析命令行参数
string parseCommandLineArgs(int argc, char* argv[]) {
    // 检查是否请求帮助
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            showHelp();
            exit(0);
        }
    }
    
    // 解析目录路径参数
    if (argc > 1) {
        string directoryPath = argv[1];
        
        // 验证参数格式（简单检查，主要是避免空参数）
        if (directoryPath.empty()) {
            cerr << "错误: 目录路径不能为空" << endl;
            cerr << endl;
            showHelp();
            exit(1);
        }
        
        return directoryPath;
    } else {
        // 交互式获取目录路径
        string directoryPath;
        cout << "请输入要扫描的目录路径 (输入 'help' 查看使用说明): " << endl;
        cout << ">> ";
        getline(cin, directoryPath);
        
        // 检查用户是否请求帮助
        if (directoryPath == "help" || directoryPath == "--help" || directoryPath == "-h") {
            showHelp();
            cout << "\n请输入要扫描的目录路径: " << endl;
            cout << ">> ";
            getline(cin, directoryPath);
        }
        
        // 验证输入
        if (directoryPath.empty()) {
            cerr << "错误: 目录路径不能为空" << endl;
            cerr << endl;
            showHelp();
            exit(1);
        }
        
        return directoryPath;
    }
}

// 打印重复文件结果
void printDuplicateFiles(const unordered_map<string, unordered_map<uintmax_t, vector<string>>>& duplicateFiles) {
    if (duplicateFiles.empty()) {
        cout << "未发现重复文件" << endl;
        return;
    }

    cout << "发现 " << duplicateFiles.size() << " 组重复文件:" << endl;
    cout << "==================================================" << endl;
    
    int groupIndex = 1;
    for (const auto& [hash, sizeMap] : duplicateFiles) {
        for (const auto& [size, paths] : sizeMap) {
            cout << "第 " << groupIndex++ << " 组重复文件:" << endl;
            cout << "  哈希值: " << hash << endl;
            cout << "  文件大小: " << size << " 字节" << endl;
            cout << "  文件列表:" << endl;
            
            for (const auto& path : paths) {
                cout << "    " << path << endl;
            }
            cout << "==================================================" << endl;
        }
    }
}

int main(int argc, char* argv[]) {
    string directoryPath = parseCommandLineArgs(argc, argv);
    
    cout << "\n开始扫描目录: " << directoryPath << endl;
    cout << "正在初始化扫描..." << endl;
    
    unordered_map<uintmax_t, vector<string>> filesBySize;
    scanDirectory(directoryPath, filesBySize);
    
    cout << "扫描完成，共发现 " << filesBySize.size() << " 组不同大小的文件" << endl;
    
    filterBySize(filesBySize);
    cout << "按大小筛选后，剩余 " << filesBySize.size() << " 组可能重复的文件" << endl;
    
    unordered_map<size_t, unordered_map<uintmax_t, vector<string>>> filesByHeaderHash;
    filterByHeaderHash(filesBySize, filesByHeaderHash);
    
    size_t potentialDuplicates = 0;
    for (const auto& [hash, sizeMap] : filesByHeaderHash) {
        for (const auto& [size, paths] : sizeMap) {
            potentialDuplicates += paths.size();
        }
    }
    cout << "按头部哈希筛选后，剩余 " << potentialDuplicates << " 个可能重复的文件" << endl;
    
    unordered_map<string, unordered_map<uintmax_t, vector<string>>> duplicateFiles;
    finalFilterByFullHash(filesByHeaderHash, duplicateFiles);
    
    printDuplicateFiles(duplicateFiles);
    
    return 0;
}
#!/bin/bash

# 编译脚本 for Dupe Hunter (使用 g++)

# 检查是否安装了 g++
if ! command -v g++ &> /dev/null
then
    echo "错误: 未找到 g++，请先安装 GCC 编译器。"
    exit 1
fi

# 检查是否安装了 OpenSSL
if ! command -v openssl &> /dev/null
then
    echo "错误: 未找到 OpenSSL，请先安装 OpenSSL 库。"
    exit 1
fi

# 编译参数
CXXFLAGS="-std=c++17 -O2 -Wall -Wextra"
LIBS="-lssl -lcrypto -lstdc++fs"

# 编译代码
echo "正在编译项目..."
g++ $CXXFLAGS dupe_hunter.cpp -o dupe_hunter $LIBS

if [ $? -eq 0 ]
then
    echo "项目编译成功！可执行文件位于 dupe_hunter。"
else
    echo "错误: 项目编译失败。"
    exit 1
fi

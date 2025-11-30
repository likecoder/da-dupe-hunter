#!/bin/bash

# 构建脚本 for Dupe Hunter

# 检查是否安装了 CMake
if ! command -v cmake &> /dev/null
then
    echo "错误: 未找到 CMake，请先安装 CMake 3.10 或更高版本。"
    exit 1
fi

# 检查是否安装了 OpenSSL
if ! command -v openssl &> /dev/null
then
    echo "错误: 未找到 OpenSSL，请先安装 OpenSSL 库。"
    exit 1
fi

# 创建构建目录
mkdir -p build
cd build

# 生成构建文件
echo "正在生成构建文件..."
cmake ..
if [ $? -ne 0 ]
then
    echo "错误: CMake 生成构建文件失败。"
    exit 1
fi

# 编译项目
echo "正在编译项目..."
make
if [ $? -ne 0 ]
then
    echo "错误: 项目编译失败。"
    exit 1
fi

echo "项目构建成功！可执行文件位于 build/dupe_hunter。"

@echo off

REM 编译脚本 for Dupe Hunter (使用 g++)

REM 检查是否安装了 g++
g++ --version >nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到 g++，请先安装 GCC 编译器。
    exit /b 1
)

REM 检查是否安装了 OpenSSL
openssl version >nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到 OpenSSL，请先安装 OpenSSL 库。
    exit /b 1
)

REM 编译参数
set CXXFLAGS=-std=c++17 -O2 -Wall -Wextra
set LIBS=-lssl -lcrypto

REM 编译代码
echo 正在编译项目...
g++ %CXXFLAGS% dupe_hunter.cpp -o dupe_hunter %LIBS%

if %errorlevel% equ 0 (
    echo 项目编译成功！可执行文件位于 dupe_hunter.exe。
) else (
    echo 错误: 项目编译失败。
    exit /b 1
)

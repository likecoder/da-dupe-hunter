@echo off

REM 构建脚本 for Dupe Hunter (Windows)

REM 检查是否安装了 CMake
cmake --version >nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到 CMake，请先安装 CMake 3.10 或更高版本。
    exit /b 1
)

REM 检查是否安装了 OpenSSL
openssl version >nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到 OpenSSL，请先安装 OpenSSL 库。
    exit /b 1
)

REM 创建构建目录
if not exist "build" mkdir build
cd build

REM 生成构建文件
echo 正在生成构建文件...
cmake ..
if %errorlevel% neq 0 (
    echo 错误: CMake 生成构建文件失败。
    exit /b 1
)

REM 编译项目
echo 正在编译项目...
cmake --build .
if %errorlevel% neq 0 (
    echo 错误: 项目编译失败。
    exit /b 1
)

echo 项目构建成功！可执行文件位于 build\Debug\dupe_hunter.exe 或 build\Release\dupe_hunter.exe。

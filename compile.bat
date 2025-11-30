@echo off

echo 编译重复文件查找工具 (C++17)...

REM 检查是否安装了g++
g++ --version > nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到g++编译器。请确保已安装MinGW或其他支持C++17的编译器，并将其添加到系统PATH中。
    pause
    exit /b 1
)

REM 编译程序
echo 正在编译 dupe_hunter.cpp...
g++ -std=c++17 -O2 dupe_hunter.cpp -o dupe_hunter.exe

if %errorlevel% neq 0 (
    echo 编译失败!
    pause
    exit /b 1
)

echo 编译成功!
echo 可执行文件: dupe_hunter.exe

REM 提供使用说明
echo.
echo 使用方法:
echo 1. 直接运行: dupe_hunter.exe
 echo    然后按照提示输入要扫描的目录路径
echo 2. 命令行参数: dupe_hunter.exe "目录路径"

echo.
echo 编译完成，按任意键退出...
pause > nul
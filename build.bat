@echo off
REM 编译脚本 for dupe-hunter
REM 使用MSVC编译器

REM 检查是否安装了MSVC
if not defined VSINSTALLDIR (
    echo 错误: 未找到MSVC编译器。请先安装Visual Studio并打开"x64 Native Tools Command Prompt for VS"。
    pause
    exit /b 1
)

REM 设置编译选项
set CXXFLAGS=/std:c++17 /O2 /EHsc
set LDFLAGS=/link /LIBPATH:"%VSINSTALLDIR%\VC\Tools\MSVC\*\lib\x64" /LIBPATH:"C:\Program Files\OpenSSL-Win64\lib"
set INCLUDES=/I"%VSINSTALLDIR%\VC\Tools\MSVC\*\include" /I"C:\Program Files\OpenSSL-Win64\include"
set LIBS=libssl.lib libcrypto.lib

REM 编译源文件
echo 正在编译 dupe-hunter.cpp...
cl.exe %CXXFLAGS% %INCLUDES% dupe-hunter.cpp %LDFLAGS% %LIBS%

if %errorlevel% equ 0 (
    echo 编译成功！可执行文件为 dupe-hunter.exe
) else (
    echo 编译失败！
)

pause
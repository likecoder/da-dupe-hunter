cmake_minimum_required(VERSION 3.12)
project(dupe-hunter)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找OpenSSL库
find_package(OpenSSL REQUIRED)

# 添加可执行文件
add_executable(dupe-hunter dupe-hunter.cpp)

# 链接OpenSSL库
target_link_libraries(dupe-hunter PRIVATE OpenSSL::SSL OpenSSL::Crypto)

# 设置编译选项
if(MSVC)
    target_compile_options(dupe-hunter PRIVATE /O2 /EHsc)
else()
    target_compile_options(dupe-hunter PRIVATE -O2 -Wall -Wextra)
endif()

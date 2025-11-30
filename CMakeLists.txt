cmake_minimum_required(VERSION 3.10)
project(dupe_hunter)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找OpenSSL库
find_package(OpenSSL REQUIRED)

# 添加可执行文件
add_executable(dupe_hunter dupe_hunter.cpp)

# 链接OpenSSL库
target_link_libraries(dupe_hunter OpenSSL::SSL OpenSSL::Crypto)

# 检查文件系统库的可用性
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_link_libraries(dupe_hunter stdc++fs)
endif()

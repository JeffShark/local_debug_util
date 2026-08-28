cmake_minimum_required(VERSION 3.14)
project(test_util_demo CXX)

# 库与示例兼容 C++11（最低标准）；按需改为 14 / 17 / 20 均可
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(demo main.cpp)
target_include_directories(demo PRIVATE include)

# MSVC：统一源文件与执行字符集为 UTF-8（避免中文日志在 GBK 控制台乱码）
if(MSVC)
  target_compile_options(demo PRIVATE /utf-8)
endif()

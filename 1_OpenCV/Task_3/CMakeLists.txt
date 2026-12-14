# CMake最低版本要求（大部分系统都满足）
cmake_minimum_required(VERSION 3.10)

# 项目名称和使用的语言
project(ArmorDetector CXX)

# 设置C++标准为C++11（OpenCV需要至少C++11）
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# === 核心配置：查找OpenCV库 ===
# find_package会在系统里找OpenCV的安装路径
# REQUIRED表示找不到就报错停止
find_package(OpenCV REQUIRED)

# 告诉编译器去哪里找头文件（比如 #include <opencv2/opencv.hpp>）
include_directories(
    ${OpenCV_INCLUDE_DIRS}   # OpenCV的头文件目录
    ${PROJECT_SOURCE_DIR}/include  # 我们自己的头文件目录
)

set(SOURCES
    src/armor_detector.cpp
)

add_executable(armor_detector ${SOURCES})
add_library(armor_detector_impl SHARED src/armor_detector_impl.cpp)
target_link_libraries(armor_detector_impl PUBLIC ${OpenCV_LIBS})
target_link_libraries(armor_detector PUBLIC armor_detector_impl)


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)



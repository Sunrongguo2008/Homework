cmake_minimum_required(VERSION 3.10)

project(part1_sign_detection CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)

add_executable(part1_sign_detection ./src/part1_sign_detection.cpp)

include_directories(
    ${OpenCV_INCLUDE_DIRS}   # OpenCV的头文件目录
)

target_link_libraries(part1_sign_detection PRIVATE ${OpenCV_LIBS})

target_compile_definitions(part1_sign_detection PRIVATE
    SIGN_DETECTION_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

cmake_minimum_required(VERSION 3.10)

project(part1_coin_extraction CXX)
project(part2_contour_area CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)

add_executable(part1_coin_extraction ./src/part1_coin_extraction.cpp)
add_executable(part2_contour_area ./src/part2_contour_area.cpp)

include_directories(
    ${OpenCV_INCLUDE_DIRS}   # OpenCV的头文件目录
)

target_link_libraries(part1_coin_extraction PRIVATE ${OpenCV_LIBS})
target_link_libraries(part2_contour_area PRIVATE ${OpenCV_LIBS})

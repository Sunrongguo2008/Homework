cmake_minimum_required(VERSION 3.28)
project(point_stats CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_library(core_lib STATIC 
    modules/core/src/point.cpp 
    modules/core/src/vec_math.cpp)
add_library(stats_lib STATIC 
    modules/stats/src/summary.cpp
    modules/stats/src/bounding_box.cpp)
add_library(io_lib STATIC 
    modules/io/src/loader.cpp
    modules/io/src/printer.cpp)

add_executable(analyzer
    apps/analyzer/main.cpp
)
target_link_libraries(analyzer PRIVATE stats_lib io_lib)

add_executable(validator
    apps/validator/main.cpp
)
target_link_libraries(validator PRIVATE io_lib)

target_link_libraries(stats_lib PRIVATE core_lib)
target_link_libraries(io_lib PRIVATE core_lib)
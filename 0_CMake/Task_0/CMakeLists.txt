cmake_minimum_required(VERSION 3.28)
project(point_stats CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_library(core_lib STATIC 
    modules/common/src/math_utils.cpp 
    modules/common/src/types.cpp)
add_library(stats_lib STATIC 
    modules/solver/src/ballistic.cpp
    modules/solver/src/predictor.cpp)
add_library(io_lib STATIC 
    modules/io/src/data_loader.cpp
    modules/io/src/logger.cpp)

add_executable(point_stats
    apps/aim_runner/main.cpp
)
target_link_libraries(point_stats PRIVATE stats_lib io_lib)

add_executable(validator
    apps/calib_check/main.cpp
)
target_link_libraries(validator PRIVATE io_lib)

target_link_libraries(stats_lib PRIVATE core_lib)
target_link_libraries(io_lib PRIVATE core_lib)
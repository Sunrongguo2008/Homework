cmake_minimum_required(VERSION 3.28)
project(point_stats CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(point_stats
    apps/aim_runner/main.cpp
    #apps/calib_check/main.cpp
    modules/common/src/math_utils.cpp
    modules/common/src/types.cpp
    modules/io/src/data_loader.cpp
    modules/io/src/logger.cpp
    modules/solver/src/ballistic.cpp
    modules/solver/src/predictor.cpp
)
#ifndef IO_LOADER_HPP
#define IO_LOADER_HPP

#include <string>
#include <vector>

#include "../../core/include/point.hpp"

std::vector<Point3D> load_points(const std::string& file_path);

#endif

#ifndef IO_PRINTER_HPP
#define IO_PRINTER_HPP

#include <string>

#include "../../core/include/point.hpp"

void print_header(const std::string& title);
void print_point_line(std::size_t index, const Point3D& p, double length);

#endif

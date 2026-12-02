#include "../include/printer.hpp"

#include <iomanip>
#include <iostream>

void print_header(const std::string& title)
{
  std::cout << "========== " << title << " ==========\n";
}

void print_point_line(std::size_t index, const Point3D& p, double length)
{
  std::cout << std::fixed << std::setprecision(2);
  std::cout << "Point #" << index << " (" << p.label << "): " << format_point(p)
            << ", norm=" << length << "\n";
}

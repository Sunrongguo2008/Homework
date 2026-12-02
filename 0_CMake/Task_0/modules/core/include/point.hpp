#ifndef CORE_POINT_HPP
#define CORE_POINT_HPP

#include <string>

struct Point3D
{
  std::string label;
  double x;
  double y;
  double z;
};

std::string format_point(const Point3D& p);

#endif

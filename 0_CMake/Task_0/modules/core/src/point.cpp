#include "../include/point.hpp"

#include <iomanip>
#include <sstream>

std::string format_point(const Point3D& p)
{
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(2) << "(" << p.x << ", " << p.y << ", " << p.z
      << ")";
  return oss.str();
}

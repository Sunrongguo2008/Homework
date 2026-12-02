#include "../include/vec_math.hpp"

#include <cmath>

double norm(const Point3D& p) { return std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z); }

double distance_between(const Point3D& a, const Point3D& b)
{
  const double dx = a.x - b.x;
  const double dy = a.y - b.y;
  const double dz = a.z - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

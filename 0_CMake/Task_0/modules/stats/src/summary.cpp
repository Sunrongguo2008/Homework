#include "../include/summary.hpp"

#include "../../core/include/vec_math.hpp"

Point3D calc_centroid(const std::vector<Point3D>& points)
{
  Point3D c{"centroid", 0.0, 0.0, 0.0};
  if (points.empty())
  {
    return c;
  }

  for (std::size_t i = 0; i < points.size(); ++i)
  {
    c.x += points[i].x;
    c.y += points[i].y;
    c.z += points[i].z;
  }

  const double n = static_cast<double>(points.size());
  c.x /= n;
  c.y /= n;
  c.z /= n;
  return c;
}

double calc_avg_norm(const std::vector<Point3D>& points)
{
  if (points.empty())
  {
    return 0.0;
  }

  double sum = 0.0;
  for (std::size_t i = 0; i < points.size(); ++i)
  {
    sum += norm(points[i]);
  }
  return sum / static_cast<double>(points.size());
}

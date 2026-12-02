#include "../include/bounding_box.hpp"

#include "../../core/include/vec_math.hpp"

BoundingBox calc_bounding_box(const std::vector<Point3D>& points)
{
  BoundingBox box{{"min", 0.0, 0.0, 0.0}, {"max", 0.0, 0.0, 0.0}};
  if (points.empty())
  {
    return box;
  }

  box.min_pt = points[0];
  box.max_pt = points[0];
  box.min_pt.label = "min";
  box.max_pt.label = "max";

  for (std::size_t i = 1; i < points.size(); ++i)
  {
    if (points[i].x < box.min_pt.x) box.min_pt.x = points[i].x;
    if (points[i].y < box.min_pt.y) box.min_pt.y = points[i].y;
    if (points[i].z < box.min_pt.z) box.min_pt.z = points[i].z;

    if (points[i].x > box.max_pt.x) box.max_pt.x = points[i].x;
    if (points[i].y > box.max_pt.y) box.max_pt.y = points[i].y;
    if (points[i].z > box.max_pt.z) box.max_pt.z = points[i].z;
  }
  return box;
}

double calc_box_diagonal(const BoundingBox& box)
{
  return distance_between(box.min_pt, box.max_pt);
}

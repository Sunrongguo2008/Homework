#ifndef STATS_BOUNDING_BOX_HPP
#define STATS_BOUNDING_BOX_HPP

#include <vector>

#include "../../core/include/point.hpp"

struct BoundingBox
{
  Point3D min_pt;
  Point3D max_pt;
};

BoundingBox calc_bounding_box(const std::vector<Point3D>& points);
double calc_box_diagonal(const BoundingBox& box);

#endif

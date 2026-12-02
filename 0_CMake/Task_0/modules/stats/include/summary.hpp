#ifndef STATS_SUMMARY_HPP
#define STATS_SUMMARY_HPP

#include <vector>

#include "../../core/include/point.hpp"

Point3D calc_centroid(const std::vector<Point3D>& points);
double calc_avg_norm(const std::vector<Point3D>& points);

#endif

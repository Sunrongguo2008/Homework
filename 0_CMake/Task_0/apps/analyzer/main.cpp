#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "../../modules/io/include/loader.hpp"
#include "../../modules/io/include/printer.hpp"
#include "../../modules/stats/include/bounding_box.hpp"
#include "../../modules/stats/include/summary.hpp"

int main(int argc, char* argv[])
{
  const std::string data_path = (argc > 1) ? argv[1] : "data/points.txt";

  print_header("Point Set Analyzer");
  const std::vector<Point3D> points = load_points(data_path);
  if (points.empty())
  {
    return 1;
  }

  const Point3D centroid = calc_centroid(points);
  const double avg_norm = calc_avg_norm(points);
  const BoundingBox box = calc_bounding_box(points);
  const double diag = calc_box_diagonal(box);

  std::cout << std::fixed << std::setprecision(2);
  std::cout << "Loaded points : " << points.size() << "\n";
  std::cout << "Centroid      : " << format_point(centroid) << "\n";
  std::cout << "Avg norm      : " << avg_norm << "\n";
  std::cout << "Bounding box  : min=" << format_point(box.min_pt)
            << ", max=" << format_point(box.max_pt) << "\n";
  std::cout << "Box diagonal  : " << diag << "\n";
  return 0;
}

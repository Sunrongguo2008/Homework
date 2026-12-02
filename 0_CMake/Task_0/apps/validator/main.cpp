#include <iostream>
#include <string>
#include <vector>

#include "../../modules/core/include/vec_math.hpp"
#include "../../modules/io/include/loader.hpp"
#include "../../modules/io/include/printer.hpp"

int main(int argc, char* argv[])
{
  const std::string data_path = (argc > 1) ? argv[1] : "data/points.txt";

  print_header("Point Data Validator");
  const std::vector<Point3D> points = load_points(data_path);
  if (points.empty())
  {
    return 1;
  }

  for (std::size_t i = 0; i < points.size(); ++i)
  {
    print_point_line(i + 1, points[i], norm(points[i]));
  }
  std::cout << "Validation passed: " << points.size() << " valid points.\n";
  return 0;
}

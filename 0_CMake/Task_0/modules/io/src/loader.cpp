#include "../include/loader.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

std::vector<Point3D> load_points(const std::string& file_path)
{
  std::vector<Point3D> points;
  std::ifstream fin(file_path.c_str());
  if (!fin.is_open())
  {
    std::cerr << "[ERROR] 无法打开数据文件: " << file_path
              << " (请检查当前目录与文件路径)\n";
    return points;
  }

  std::string line;
  while (std::getline(fin, line))
  {
    if (line.empty() || line[0] == '#')
    {
      continue;
    }
    std::istringstream iss(line);
    Point3D p;
    if (iss >> p.label >> p.x >> p.y >> p.z)
    {
      points.push_back(p);
    }
  }
  return points;
}

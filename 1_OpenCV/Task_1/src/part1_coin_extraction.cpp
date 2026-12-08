#include <filesystem>
#include <fstream>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <vector>

int main() {
  // 清空文件夹
  std::error_code ec;
  std::filesystem::remove_all("../output", ec);
  std::filesystem::create_directories("../output", ec);
  std::ofstream("../output/.gitkeep").close();

  cv::Mat img = cv::imread("../input/coins.png");
  if (img.empty()) {
    std::cerr << "读取图片失败!" << std::endl;
    return -1;
  }
  cv::Mat grey;
  cv::cvtColor(img, grey, cv::COLOR_BGR2GRAY);

  std::vector<cv::Vec3f> circles;
  double dp = 1;
  double minDist = 70; // 两个圆心之间的最小距离
  double param1 = 120; // Canny 边缘检测的较大阈值
  double param2 = 30;  // 累加器阈值
  int min_radius = 30; // 圆形半径的最小值
  int max_radius = 60; // 圆形半径的最大值

  cv::GaussianBlur(grey, grey, cv::Size(9, 9), 2, 2); // 平滑滤波
  HoughCircles(grey, circles, cv::HOUGH_GRADIENT, dp, minDist, param1, param2,
               min_radius, max_radius);
  // circle 前两个参数是圆形的中心坐标，第三个参数是圆形的半径

  for (int i = 0; i < circles.size(); i++) {
    int x = cvRound(circles[i][0]), y = cvRound(circles[i][1]);
    int r = cvRound(circles[i][2]);

    cv::Point center(x, y);
    // cvRound 四舍五入
    circle(img, center, 3, cv::Scalar(0, 255, 0), -1, cv::LINE_AA, 0);
    circle(img, center, r, cv::Scalar(0, 0, 255), 3, cv::LINE_AA, 0);

    cv::Rect roi(x - r, y - r, 2 * r, 2 * r); // 创建感兴趣区域
    cv::Mat const cropped = img(roi);
    std::string num = std::to_string(i+1);
    if (i < 10-1)
      num = '0' + num;
    cv::imwrite("../output/part1_coin_" + num + ".png", cropped);
  }

  cv::imshow("coin", img);
  cv::waitKey(0);
  return 0;
}
// #include <algorithm>
// #include <filesystem>
#include <iostream>
#include <opencv2/core/types.hpp>
#include <opencv2/opencv.hpp>
#include <vector>

int main() {
  cv::Mat img = cv::imread("../input/shapes.png");
  if (img.empty()) {
    std::cerr << "读取图片失败!" << std::endl;
    return -1;
  }

  //   std::error_code ec;
  //   std::filesystem::create_directories("../output", ec);
  //   if (ec) {
  //     std::cerr << "创建输出目录失败: " << ec.message() << std::endl;
  //     return -1;
  //   }

  cv::Mat mask;
  cv::cvtColor(img, mask, cv::COLOR_BGR2GRAY);
  cv::threshold(mask, mask, 250, 255, cv::THRESH_BINARY_INV);
  // thresh：二值化的阈值  maxval：二值化过程的最大值

  cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
  cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel); // 开运算

  //   cv::imshow("1", mask);
  //   cv::waitKey(30);

  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
  // CHAIN_APPROX_SIMPLE:只保留该方向的终点坐标，例如一个矩形轮廓只需要4个点来保持轮廓信息
  std::string winname = "Contour area";
  cv::namedWindow(winname, cv::WINDOW_AUTOSIZE);
  int minS = 0, maxS = 10086;
  cv::createTrackbar("minbar", winname, &minS, 88888);
  cv::createTrackbar("maxbar", winname, &maxS, 88888);
  // value：指向整数变量的指针，该指针指向的值反映滑块的位置
  // count:滑动条最大值

  //  实时显示面积范围内的轮廓，按 q 后保存当前结果。
  cv::Mat result;
  int key;
  while (key != 'q' && key != 'Q') {
    result = img.clone();
    for (int i = 0; i < contours.size(); i++) {
      auto &contour = contours[i];
      double S = cv::contourArea(contour);
      if (S < minS || S > maxS) {
        continue;
      }

      cv::drawContours(result, contours, static_cast<int>(i),
                       cv::Scalar(0, 0, 255), 2);
      cv::Rect outrect = cv::boundingRect(contour); // 外接矩形
      cv::Point rectcenterpoint = {outrect.x + (outrect.width) / 2,
                                   outrect.y + (outrect.height) / 2};
      // 外接矩形中心点
      cv::putText(result, cv::format("%.0f", S), rectcenterpoint,
                  cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 0, 255), 1,
                  cv::LINE_AA);
    }

    cv::imshow(winname, result);
    key = cv::waitKey(30);
  }

  // 保存最终筛选结果。
  if (!cv::imwrite("../output/part2_contour_area.png", result)) {
    std::cerr << "保存结果图片失败!" << std::endl;
    return -1;
  }
  return 0;
}
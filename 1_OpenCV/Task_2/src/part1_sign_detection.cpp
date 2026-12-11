#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// 提取并拉正指定 HSV 颜色范围的最大指示牌，同时在 img_copy 上用红框标出
cv::Mat processimg(cv::Mat &img, cv::Mat &hsv, cv::Scalar &lower,
                   cv::Scalar &upper, cv::Mat &img_copy) {
  // 复合的变白，否则变黑
  cv::Mat mask;
  cv::inRange(hsv, lower, upper, mask);

  cv::morphologyEx(mask, mask, cv::MORPH_OPEN,
                   cv::getStructuringElement(cv::MORPH_RECT, {5, 5}));
  cv::morphologyEx(mask, mask, cv::MORPH_CLOSE,
                   cv::getStructuringElement(cv::MORPH_RECT, {15, 15}));

  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

  // 找出面积最大的轮廓[]()
  auto best =
      std::max_element(contours.begin(), contours.end(), [](auto &a, auto &b) {
        return cv::contourArea(a) < cv::contourArea(b);
      });

  cv::Point2f corner[4];
  cv::minAreaRect(*best).points(corner);
  // 根据轮廓产生最小外接矩形，同时赋值四个顶点

  for (int i = 0; i < 4; i++)
    cv::line(img_copy, corner[i], corner[(i + 1) % 4], cv::Scalar(0, 0, 255),
             3);

  // 左上 x+y 最小，右下 x+y 最大；右上 y-x 最小，左下 y-x 最大
  cv::Point2f zs = corner[0], ys = corner[0], yx = corner[0], zx = corner[0];
  for (auto &p : corner) {
    if (p.x + p.y < zs.x + zs.y)
      zs = p;
    if (p.x + p.y > yx.x + yx.y)
      yx = p;
    if (p.y - p.x < ys.y - ys.x)
      ys = p;
    if (p.y - p.x > zx.y - zx.x)
      zx = p;
  }

  int w = cvRound(cv::norm(ys - zs)); // 左上到右上：宽
  int h = cvRound(cv::norm(zx - zs)); // 左上到左下：高
  // norm直线距离
  // cvRound四舍五入成像素
  std::vector<cv::Point2f> imgcorner = {zs, ys, yx, zx};
  std::vector<cv::Point2f> dstcorner = {{0, 0},
                                        {float(w - 1), 0},
                                        {float(w - 1), float(h - 1)},
                                        {0, float(h - 1)}};
  // 宽度为 w 的图像，横坐标范围是 0 到 w - 1


  cv::Mat result;
  cv::warpPerspective(img, result,
                      cv::getPerspectiveTransform(imgcorner, dstcorner), {w, h},
                      cv::INTER_LINEAR);
  return result;
}

int main() {

  // 清空文件夹
  std::error_code ec;
  std::filesystem::remove_all("../blue", ec);
  std::filesystem::create_directories("../blue", ec);
  std::ofstream("../blue/.gitkeep").close();
  std::filesystem::remove_all("../green", ec);
  std::filesystem::create_directories("../green", ec);
  std::ofstream("../green/.gitkeep").close();

  // std::string root = SIGN_DETECTION_PROJECT_DIR;
  // CMake 传入的项目根目录

  // HSV:色度 饱和度 灰度
  cv::Scalar blue0(100, 100, 50);
  cv::Scalar blue1(125, 255, 255);
  cv::Scalar green0(65, 90, 50);
  cv::Scalar green1(95, 255, 255);

  for (int i = 1; i <= 3; i++) {
    std::string path_num = std::to_string(i);
    // cv::Mat img = cv::imread(root + "/images/test" + path_num + ".png");
    cv::Mat img = cv::imread("../images/test" + path_num + ".png");
    cv::Mat img_copy = img.clone(); // 拷贝来画框

    cv::Mat hsv;
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);

    // cv::imwrite(root + "/blue/part1_blue_" + path_num + ".png",
    //             processimg(img, hsv, blue0, blue1, img_copy));
    // cv::imwrite(root + "/green/part1_green_" + path_num + ".png",
    //             processimg(img, hsv, green0, green1, img_copy));
    // cv::imwrite(root + "/result/part1_result_" + path_num + ".png",
    // img_copy);

    cv::imwrite("../blue/part1_blue_" + path_num + ".png",
                processimg(img, hsv, blue0, blue1, img_copy));
    cv::imwrite("../green/part1_green_" + path_num + ".png",
                processimg(img, hsv, green0, green1, img_copy));
    cv::imwrite("../blue/part1_blue_" + path_num + ".png", img_copy);
    cv::imwrite("../green/part1_green_" + path_num + ".png", img_copy);
  }

  return 0;
}

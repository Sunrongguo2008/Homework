#include "armor_detector.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <opencv2/core/types.hpp>
#include <string>

// 使用固定的英文窗口名，避免不同图形后端对中文窗口名的编码处理不一致
namespace {
const char *const maskWindow = "1 - Color Mask";
const char *const contoursWindow = "2 - Contours";
const char *const lightBarsWindow = "3 - LightBars";
} // namespace

void ArmorDetector::setDebugMode(bool showColorMask, bool showAllContours,
                                 bool showFilteredLightBars,
                                 bool showrect) // 【调试开关】
{
  debugWindowsReady_ = false;
  showColorMask_ = showColorMask;
  showAllContours_ = showAllContours;
  showFilteredLightBars_ = showFilteredLightBars;
  showrect_ = showrect;
}

void ArmorDetector::enableDebug() // 【调试全开】
{
  setDebugMode(true, true, true, true);
  std::cout << "[调试模式] 已开启所有调试窗口\n";
}

void ArmorDetector::disableDebug() // 【调试全关】
{
  setDebugMode(false, false, false, false);
  std::cout << "[调试模式] 已关闭所有调试窗口\n";
}


//===========【7】绘制结果===============
void ArmorDetector::drawResults(cv::Mat &image,
                                const std::vector<ArmorPlate> &armors) {
  // 画灯条边框，并取两条短边的中点
  auto drawLightBar = [&](const LightBar &bar, cv::Point2f &top,
                          cv::Point2f &bottom) {
    cv::Point2f vertices[4];
    bar.rect.points(vertices);

    if (showrect_) {
      for (int i = 0; i < 4; i++) {
        cv::line(image, vertices[i], vertices[(i + 1) % 4],
                 cv::Scalar(0, 255, 0), 2);
      }
    }

    bar.endpoints(top, bottom);
  };

  for (const auto &armor : armors) {
    cv::Point2f leftTop, leftBottom, rightTop, rightBottom;
    drawLightBar(armor.left, leftTop, leftBottom);
    drawLightBar(armor.right, rightTop, rightBottom);

    // 连接四个已有的显示点，形成闭合轮廓
    cv::line(image, leftTop, rightTop, cv::Scalar(0, 255, 0), 2);
    cv::line(image, rightTop, rightBottom, cv::Scalar(0, 255, 0), 2);
    cv::line(image, leftBottom, rightBottom, cv::Scalar(0, 255, 0), 2);
    cv::line(image, leftBottom, leftTop, cv::Scalar(0, 255, 0), 2);

    // 画装甲板中心点
    // circle: 画圆，参数：图像, 圆心, 半径, 颜色, 粗细(-1表示实心)
    cv::circle(image, armor.center, 5, cv::Scalar(0, 0, 255), -1);

    // 在中心点旁边写文字"CENTER"
    // putText: 写文字，参数：图像, 文字, 位置, 字体, 大小, 颜色, 粗细
    cv::putText(image, "CENTER", cv::Point(armor.center.x + 10, armor.center.y),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 2);
    // cv::putText(image,
    std::to_string(armor.center.x) + " " + std::to_string(armor.center.y),
        cv::Point(armor.center.x + 10, armor.center.y),
        cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255);
  }
}

//===========【】主检测函数===============
std::vector<ArmorPlate> ArmorDetector::detectDebug(cv::Mat &image) {
  // 首帧创建调试窗口，后续帧只刷新画面
  if (!debugWindowsReady_) {
    if (showColorMask_) {
      cv::namedWindow(maskWindow, cv::WINDOW_NORMAL);
    }
    if (showAllContours_) {
      cv::namedWindow(contoursWindow, cv::WINDOW_NORMAL);
    }
    if (showFilteredLightBars_) {
      cv::namedWindow(lightBarsWindow, cv::WINDOW_NORMAL);
    }
    debugWindowsReady_ = true;
  }

  DebugData debug;
  auto armors = detectImpl(image, &debug);
  std::cout << "\n\n------------------------------\n";

  // 【调试1】显示二值图
  if (showColorMask_) {
    cv::imshow(maskWindow, debug.mask);
    std::cout << "[INFO] 二值图已显示\n";
  }

  // 步骤2：查找轮廓
  const auto &contours = debug.contours;
  std::cout << "【2】可能的轮廓数：" << contours.size() << "\n";
  // 【调试2】显示所有轮廓（未筛选）
  if (showAllContours_) {
    cv::Mat debugImage = image.clone(); // 复制原图，避免污染
    // drawContours: 画轮廓的专用函数
    // 参数：图像, 轮廓列表, 轮廓索引(-1表示画所有), 颜色, 粗细
    cv::drawContours(debugImage, contours, -1, cv::Scalar(255, 0, 255), 2);

    // 在每个轮廓上标注序号
    for (size_t i = 0; i < contours.size(); i++) {
      cv::Moments m = cv::moments(contours[i]);
      if (m.m00 != 0) {
        cv::Point center(m.m10 / m.m00, m.m01 / m.m00);
        cv::putText(debugImage, std::to_string(i + 1), center,
                    cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 0), 2);
      }
    }

    cv::imshow(contoursWindow, debugImage);
    std::cout << "[INFO] 所有轮廓已显示（紫色框）\n";
  }

  // 步骤3：筛选灯条
  const auto &lightBars = debug.lightBars;
  std::cout << "【3】轮廓经过筛选，符合灯条特征的：" << lightBars.size()
            << "\n";
  std::cout << "\n\n------------------------------\n";

  // 【调试窗口3】显示筛选后的灯条
  if (showFilteredLightBars_) {
    cv::Mat debugImage = image.clone(); // 复制原图

    for (size_t i = 0; i < lightBars.size(); i++) {
      const auto &bar = lightBars[i];

      // 画旋转矩形（蓝色）
      cv::Point2f vertices[4];
      bar.rect.points(vertices);
      for (int j = 0; j < 4; j++) {
        cv::line(debugImage, vertices[j], vertices[(j + 1) % 4],
                 cv::Scalar(255, 0, 0), 2); // 蓝色
      }

      // 画中心点（黄色）
      cv::circle(debugImage, bar.center, 3, cv::Scalar(0, 255, 255), -1);

      // 标注序号和长宽比
      float aspectRatio = bar.length / bar.width;
      std::string label = std::to_string(i + 1) + " (" +
                          std::to_string((int)aspectRatio) + ":1)" +
                          std::to_string((int)bar.angle);
      cv::putText(debugImage, label, cv::Point(bar.center.x + 10, bar.center.y),
                  cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 255), 2);
    }

    cv::imshow(lightBarsWindow, debugImage);
    std::cout << "[INFO] 筛选后的灯条已显示（蓝色框）\n";
  }

  // 步骤4-6：配对灯条，找出装甲板
  for (const auto &pair : debug.rejectedPairs) {
    if (pair.reason == RejectedPair::LengthRatio) {
      std::cout << pair.first + 1 << " " << pair.second + 1
                << ": 两条长度差太大: " << pair.value << "\n";
    } else {
      std::cout << "间距: " << pair.value << " 灯条长度: " << pair.averageLength << "\n";
      std::cout << pair.first + 1 << " " << pair.second + 1
                << ": 间距不是灯条长度的1-4倍: " << pair.value << " " << pair.averageLength << "\n";
    }
  }
  std::cout << "【5】灯条之间，配对装甲板数目：" << armors.size() << "\n";
  std::cout << "\n\n------------------------------\n";

  // 步骤7：绘制结果
  drawResults(image, armors);

  return armors;
}

/* 【主函数】
 * ./armor_detector <mode> <path> [color]
 * ./armor_detector image imgs/red_straight_ahead.png red
 * ./armor_detector video videos/armor.avi blue
 */

int main(int argc, char **argv) {
  std::string mode = "all_format";
  // std::string mode = "image";
  // std::string mode = "video";

  // std::string path = "../imgs/blue_tilted_left.png";
  // std::string path = "../imgs/blue_straight_ahead.png";
  // std::string path = "../imgs/blue_tilted_left.png";
  // std::string path = "../imgs/blue_tilted_right.png";
  // std::string path = "../imgs/test.png";

  // std::string path = "../imgs/red_straight_ahead.png";
  // std::string path = "../imgs/red_tilted_left.png";
  // std::string path = "../imgs/red_tilted_right.png";

  std::string path = "../videos/armor.avi";

  // std::string colorStr = "blue";
  //  std::string colorStr = "red";
  std::string colorStr = "all";

  bool debugMode = true;
  // bool debugMode = false;

  // 不传参数时使用上面的调试配置
  if (argc == 2 || argc > 4) {
    std::cout << "用法: " << argv[0]
              << " <image|video|all_format> <path> [red|blue|all]\n";
    return -1;
  }
  if (argc >= 3) {
    mode = argv[1];
    path = argv[2];
    colorStr = (argc == 4) ? argv[3] : "all";
  }

  // 自动模式：先尝试读取图片，读不到再按视频打开
  cv::Mat image;
  if (mode == "image" || mode == "all_format") {
    image = cv::imread(path);
    if (mode == "all_format") {
      mode = image.empty() ? "video" : "image";
    }
  }

  // 创建检测器对象
  ArmorDetector detector;

  // 设置目标颜色
  if (colorStr == "blue") {
    detector.setTargetColor(ArmorDetector::BLUE);
    std::cout << "检测模式: 蓝色装甲板\n";
  } else if (colorStr == "red") {
    detector.setTargetColor(ArmorDetector::RED);
    std::cout << "检测模式: 红色装甲板\n";
  } else if (colorStr == "all") {
    detector.setTargetColor(ArmorDetector::ALL);
    std::cout << "检测模式: 全部装甲板\n";
  } else {
    std::cout << "[ERROR] 你个扎啤瞎填参数！\n";
    return -1;
  }

  // === 启用调试模式 ===
  if (debugMode) {
    detector.enableDebug();
    std::cout << "[INFO]调试模式\n";
  }

  // === 图片模式 ===
  if (mode == "image") {
    /* imread: 读取图片文件
     * 参数：文件路径
     * 返回：cv::Mat对象（OpenCV的图像数据结构）
     *
     * cv::Mat是什么？
     * - 一个多维数组，存储图像的像素数据
     * - 对于彩色图：Mat是3维的 [高度][宽度][通道]
     * - 通道顺序是BGR（注意不是RGB！）
     *   通道0=蓝色, 通道1=绿色, 通道2=红色
     * https://www.runoob.com/opencv/opencv-first-example.html
     */
    if (image.empty()) {
      std::cerr << "[ERROR]你个扎啤：无法读取图片 " << path << std::endl;
      return -1;
    }

    std::cout << "图片尺寸: " << image.cols << "x" << image.rows << std::endl;

    // 执行检测
    auto armors = detector.detectDebug(image);

    std::cout << "检测到 " << armors.size() << " 个装甲板\n";

    // 显示结果
    /* namedWindow + imshow: 显示图像的标准流程
     * namedWindow: 创建一个窗口
     * - 参数1：窗口名称
     * - 参数2：WINDOW_NORMAL表示窗口大小可调整
     *
     * imshow: 在窗口中显示图像
     * - 参数1：窗口名称（和namedWindow的名称对应）
     * - 参数2：要显示的Mat对象
     * https://www.runoob.com/opencv/opencv-first-example.html
     */
    cv::namedWindow("Detection Result", cv::WINDOW_NORMAL);
    cv::imshow("Detection Result", image);

    /* waitKey: 等待键盘输入
     * 参数：等待时间（毫秒），0表示无限等待
     * 返回：按下的按键的ASCII码
     *
     * 为什么需要？
     * - imshow只是把图像数据发送到窗口
     * - waitKey才真正刷新窗口显示
     * - 如果不调用waitKey，窗口会一闪而过
     */
    std::cout << "按 q/Q 或其他任意键退出...\n";
    cv::waitKey(0);
  }
  // === 视频模式 ===
  else if (mode == "video") {
    /* VideoCapture: OpenCV的视频读取类
     * 功能：逐帧读取视频文件或摄像头
     * 参数：文件路径（或摄像头ID，比如0表示第一个摄像头）
     * https://www.runoob.com/opencv/cpp-opencv-video.html
     */
    cv::VideoCapture cap(path);

    if (!cap.isOpened()) {
      std::cerr << "[INFO]你个扎啤：无法打开视频 " << path << std::endl;
      return -1;
    }

    std::cout << "视频帧率: " << cap.get(cv::CAP_PROP_FPS) << " fps\n";
    std::cout << "视频尺寸: " << cap.get(cv::CAP_PROP_FRAME_WIDTH) << "x"
              << cap.get(cv::CAP_PROP_FRAME_HEIGHT) << std::endl;

    cv::Mat frame;
    int frameCount = 0;
    bool paused = false;
    bool running = true;
    cv::namedWindow("Video Detection", cv::WINDOW_NORMAL);
    // 空格暂停/继续，A 后退一帧，D 前进一帧，Q 退出

    /* 视频处理循环：
     * cap.read(frame)会读取下一帧到frame中
     * 返回true表示读取成功，false表示视频结束
     * https://www.runoob.com/opencv/opencv-video.html
     */
    while (running) {
      // 读取一帧
      bool ret = cap.read(frame);
      if (!ret || frame.empty()) {
        std::cout << "视频播放完毕\n";
        break;
      }

      frameCount++;

      // 执行检测
      auto armors = detector.detectDebug(frame);

      // 在左上角显示帧号和检测数量
      std::string info = "Frame: " + std::to_string(frameCount) +
                         " | Armors: " + std::to_string(armors.size());
      cv::putText(frame, info, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1,
                  cv::Scalar(255, 255, 0), 2);

      // 显示当前帧
      cv::imshow("Video Detection", frame);

      // 暂停时只等待按键，不重复检测当前帧
      do {
        int key = cv::waitKey(paused ? 0 : 1);
        if (key == 'q' || key == 'Q') {
          running = false;
          break;
        } else if (key == ' ') {
          paused = !paused;
        } else if (key == 'a' || key == 'A') {
          paused = true;
          if (frameCount == 1) {
            continue;
          }

          // 显示帧号从1开始，视频帧下标从0开始
          if (!cap.set(cv::CAP_PROP_POS_FRAMES, frameCount - 2)) {
            std::cerr << "[WARN]无法后退一帧\n";
            continue;
          }
          frameCount -= 2;
          break;
        } else if (key == 'd' || key == 'D') {
          paused = true;
          break;
        }
      } while (paused);
    }

    // 释放视频资源
    cap.release();
  } else {
    std::cerr << "[WARN]你个扎啤：未知模式 " << mode << std::endl;
    std::cerr << "请使用 'image'、'video' 或 'all_format'\n";
    return -1;
  }

  // 关闭所有OpenCV窗口
  cv::destroyAllWindows();

  return 0;
}

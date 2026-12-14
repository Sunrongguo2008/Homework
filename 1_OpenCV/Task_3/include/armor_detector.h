#ifndef ARMOR_DETECTOR_H
#define ARMOR_DETECTOR_H

#include <opencv2/opencv.hpp> // OpenCV的总头文件
#include <vector>

// 灯条结构体：描述一个灯条的属性
struct LightBar {
  cv::RotatedRect rect; // OpenCV的旋转矩形（可以斜着的矩形）
                        // 包含：中心点、宽高、旋转角度

  float length;       // 灯条长度（长边）
  float width;        // 灯条宽度（短边）
  float angle;        // 旋转角度（相对水平线）
  cv::Point2f center; // 中心点坐标

  // 取两条短边的中点，按图像中的上、下顺序返回灯条端点
  void endpoints(cv::Point2f &top, cv::Point2f &bottom) const;
};

// 装甲板结构体：由两个灯条组成
struct ArmorPlate {
  LightBar left;      // 左侧灯条
  LightBar right;     // 右侧灯条
  cv::Point2f center; // 装甲板中心（两个灯条中心的中点）
};

class ArmorDetector {
public:
  // 枚举：目标颜色（只能是RED或BLUE）
  enum TargetColor { RED, BLUE, ALL };

  // 构造函数：创建检测器对象
  ArmorDetector();

  // 设置要检测的颜色（红色还是蓝色）
  void setTargetColor(TargetColor color);

  // 核心函数：检测图像中的装甲板
  // 参数：输入图像
  // 返回：检测到的装甲板列表
  std::vector<ArmorPlate> detect(cv::Mat &image);

  // 调试程序入口：显示中间结果并绘图
  std::vector<ArmorPlate> detectDebug(cv::Mat &image);

  // 设置调试开关（显示中间处理步骤）
  void setDebugMode(bool showColorMask, bool showAllContours,
                    bool showFilteredLightBars, bool showrect);

  // 便捷函数：开启所有调试窗口
  void enableDebug();

  // 便捷函数：关闭所有调试窗口
  void disableDebug();

private:
  struct RejectedPair {
    size_t first, second;
    float value, averageLength;
    enum Reason { LengthRatio, Distance } reason;
  };

  struct DebugData {
    cv::Mat mask;
    std::vector<std::vector<cv::Point>> contours;
    std::vector<LightBar> lightBars;
    std::vector<RejectedPair> rejectedPairs;
  };

  std::vector<ArmorPlate> detectImpl(cv::Mat &image, DebugData *debug);

  TargetColor targetColor_; // 当前要检测的颜色

  // HSV颜色阈值（稍后解释什么是HSV）
  cv::Scalar lowerRed1_, upperRed1_; // 红色范围1（0-10°）
  cv::Scalar lowerRed2_, upperRed2_; // 红色范围2（170-180°）
  cv::Scalar lowerBlue_, upperBlue_; // 蓝色范围

  // 调试开关
  bool debugWindowsReady_ = false; // 当前配置的调试窗口是否已创建
  bool showColorMask_;             // 显示步骤1的二值图
  bool showAllContours_;           // 显示所有轮廓（未筛选）
  bool showFilteredLightBars_;     // 显示筛选后的灯条
  bool showrect_;                  // 显示边框矩形

  // 【1】颜色筛选，提取目标颜色区域
  cv::Mat colorFilter(const cv::Mat &image);

  // 【2】从二值图中找到所有轮廓
  std::vector<std::vector<cv::Point>> findContours(const cv::Mat &binary);

  // 【3】从轮廓中筛选出符合灯条特征的
  std::vector<LightBar>
  filterLightBars(const std::vector<std::vector<cv::Point>> &contours);

  // 【4】判断一个轮廓是否是合格的灯条
  bool isValidLightBar(const cv::RotatedRect &rect, const int i);

  // 【5】将灯条两两配对，找出装甲板
  std::vector<ArmorPlate>
  matchArmorPlates(const std::vector<LightBar> &lightBars, DebugData *debug);

  // 【6】判断两个灯条能否组成装甲板
  bool isValidArmorPair(const LightBar &left, const LightBar &right,
                        const size_t i, const size_t j, DebugData *debug);

  // 【7】在图像上画出检测结果
  void drawResults(cv::Mat &image, const std::vector<ArmorPlate> &armors);
};

std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat &bgr);

// 这是头文件防重复包含保护的结尾：与文件开头的 #ifndef 配对；
// 当文件通过 #include 重复被包含时，若 ARMOR_DETECTOR_H
// 已定义，则跳过本文件中间的全部内容
#endif // ARMOR_DETECTOR_H

#include "armor_detector.h"
#include <algorithm>
#include <cmath>
#include <opencv2/core/types.hpp>

void LightBar::endpoints(cv::Point2f &top, cv::Point2f &bottom) const {
  cv::Point2f vertices[4];
  rect.points(vertices);

  // 短边中点位于灯条的两端，不依赖旋转矩形的角点编号含义
  int edge = cv::norm(vertices[1] - vertices[0]) <
                     cv::norm(vertices[2] - vertices[1])
                 ? 0
                 : 1;
  top = (vertices[edge] + vertices[edge + 1]) * 0.5f;
  bottom = (vertices[edge + 2] + vertices[(edge + 3) % 4]) * 0.5f;

  if (top.y > bottom.y || (top.y == bottom.y && top.x > bottom.x)) {
    std::swap(top, bottom);
  }
}

ArmorDetector::ArmorDetector() // 【构造函数】初始化检测器
{
  targetColor_ = ALL;

  showColorMask_ = false;         // 二值图
  showAllContours_ = false;       // 轮廓
  showFilteredLightBars_ = false; // 灯条
  showrect_ = true;

  /*
   * - H 色调 (OpenCV里缩放到0-180)
   *   红色=0°/180°, 绿色=60°, 蓝色=120°
   * - S 饱和度 颜色的纯度，0-255
   *   0=灰色, 255=纯色
   * - V 亮度，0-255
   *   0=黑色, 255=最亮
   */

  // 红1（橙红）
  lowerRed1_ = cv::Scalar(0, 70, 230);   // (H_min, S_min, V_min)
  upperRed1_ = cv::Scalar(30, 255, 255); // (H_max, S_max, V_max)

  // 红2（紫红）
  lowerRed2_ = cv::Scalar(170, 100, 100);
  upperRed2_ = cv::Scalar(180, 255, 255);

  // 蓝
  // lowerBlue_ = cv::Scalar(80, 0, 200);
  lowerBlue_ = cv::Scalar(80, 50, 230);
  upperBlue_ = cv::Scalar(130, 255, 255);
}

void ArmorDetector::setTargetColor(TargetColor color) // 【设置目标颜色】
{
  targetColor_ = color;
}

//===========【1】颜色转二值图===============
cv::Mat ArmorDetector::colorFilter(const cv::Mat &image) //
// 提取颜色，二值图
{
  cv::Mat hsv;
  // cvtColor: 颜色空间转换函数
  // 参数：输入图像, 输出图像, 转换类型
  cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

  cv::Mat mask;

  if (targetColor_ == RED) {
    // 红色需要合并两个范围
    cv::Mat mask1, mask2;

    // inRange: 颜色范围筛选，像素值在[lower, upper]内→255，否则→0
    // 参数：输入图像, 下界, 上界, 输出二值图
    cv::inRange(hsv, lowerRed1_, upperRed1_, mask1);
    cv::inRange(hsv, lowerRed2_, upperRed2_, mask2);

    mask = mask1 | mask2; // 合并
  } else if (targetColor_ == BLUE) {
    cv::inRange(hsv, lowerBlue_, upperBlue_, mask);
  } else if (targetColor_ == ALL) {
    cv::Mat mask1, mask2, mask3;
    cv::inRange(hsv, lowerRed1_, upperRed1_, mask1);
    cv::inRange(hsv, lowerRed2_, upperRed2_, mask2);
    cv::inRange(hsv, lowerBlue_, upperBlue_, mask3);
    mask = mask1 | mask2 | mask3;
  }

  /* === 形态学操作：消除噪点 ===
   *
   * 为什么需要？
   * - inRange后的mask会有很多小噪点（孤立的白点）
   * - 也可能有小黑洞（灯条内部的小黑点）
   *
   * morphologyEx做什么？
   * - MORPH_CLOSE (闭运算): 先膨胀后腐蚀
   *   作用：填充小黑洞，连接断裂的区域
   * - MORPH_OPEN (开运算): 先腐蚀后膨胀
   *   作用：去除小白点噪声
   *
   * getStructuringElement：创建结构元素（像一个小刷子）
   * - MORPH_RECT：矩形刷子
   * - Size(5,5)：刷子大小5x5像素
   */
  cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
  cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel); // 闭运算
  cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);  // 开运算

  return mask;
}
//===========【2】轮廓===============
std::vector<std::vector<cv::Point>>
ArmorDetector::findContours(const cv::Mat &binary) {
  std::vector<std::vector<cv::Point>> contours;

  /* findContours: 轮廓检测函数
   * binary: 输入二值图
   * contours: 输出的轮廓列表（二维数组，每个轮廓是一组点）
   * RETR_EXTERNAL: 只检测最外层轮廓（忽略嵌套的内部轮廓）
   * CHAIN_APPROX_SIMPLE: 压缩轮廓，只保留关键点。比如一条直线，只保留起点和终点
   * https://www.runoob.com/opencv/opencv-image-contour-detection.html
   */
  cv::findContours(binary, contours, cv::RETR_EXTERNAL,
                   cv::CHAIN_APPROX_SIMPLE);
  return contours;
}

//===========【2】筛选灯条===============
std::vector<LightBar> ArmorDetector::filterLightBars(
    const std::vector<std::vector<cv::Point>> &contours)
// 从所有轮廓中找出符合灯条特征的
{

  std::vector<LightBar> lightBars;
  int i = 0;
  for (const auto &contour : contours) {
    i++;
    // 轮廓点数太少，跳过（至少需要5个点才能拟合椭圆）
    if (contour.size() < 5) {
      continue;
    }

    /* minAreaRect: 最小外接矩形
     * 功能：给一组点，找到能包住它们的最小旋转矩形
     * 返回：RotatedRect对象，包含中心、宽高、旋转角度
     * RotatedRect可以斜着，贴合灯条形状
     * https://www.runoob.com/opencv/opencv-image-contour-detection.html
     */
    cv::RotatedRect rect = cv::minAreaRect(contour);

    // 检查这个矩形是否符合灯条特征
    if (!isValidLightBar(rect, i))
      continue;

    // 创建灯条对象并保存属性
    LightBar bar;
    bar.rect = rect;
    bar.center = rect.center;
    bar.angle = rect.angle;

    // 确保length是长边，width是短边
    bar.length = std::max(rect.size.width, rect.size.height);
    bar.width = std::min(rect.size.width, rect.size.height);

    lightBars.push_back(bar);
  }
  return lightBars;
}

//===========【4】判断合格灯条===============
bool ArmorDetector::isValidLightBar(const cv::RotatedRect &rect, const int i) {
  float width = rect.size.width;
  float height = rect.size.height;

  // 避免除以0
  if (width < 1 || height < 1)
    return false;

  // 计算长宽比（灯条应该很细长）
  float aspectRatio = std::max(width, height) / std::min(width, height);

  // 条件1：长宽比要在合理范围（不好）

  // if (aspectRatio < 2.5 || aspectRatio > 10){
  /*
  if (aspectRatio < 1 || aspectRatio > 10)
  {
      std::cout << "第" << i << "个:长宽比不合理:" << aspectRatio << "\n";
      return false;
  }*/

  // 条件2：面积过滤
  float area = width * height;
  // if (area < 50 || area > 5000)
  // if (area < 50 || area > 6000)
  if (area < 500) {
    return false;
    
  }

  // 条件3：灯条应该接近竖直（不好）
  // 没写

  return true;
}

//===========【5】两两配对灯条===============
std::vector<ArmorPlate>
ArmorDetector::matchArmorPlates(const std::vector<LightBar> &lightBars, DebugData *debug) {

  std::vector<ArmorPlate> armors;

  // 双层循环：尝试所有可能的配对
  for (size_t i = 0; i < lightBars.size(); i++) {
    for (size_t j = i + 1; j < lightBars.size(); j++) {
      const LightBar &bar1 = lightBars[i];
      const LightBar &bar2 = lightBars[j];

      // 确定左右灯条（左边的x坐标小）
      const LightBar &left = (bar1.center.x < bar2.center.x) ? bar1 : bar2;
      const LightBar &right = (bar1.center.x < bar2.center.x) ? bar2 : bar1;

      // 检查这两个灯条能否组成装甲板
      if (!isValidArmorPair(left, right, i, j, debug))
        continue;

      // 创建装甲板对象
      ArmorPlate armor;
      armor.left = left;
      armor.right = right;
      // 中心点：两个灯条中心的中点
      armor.center.x = (left.center.x + right.center.x) / 2;
      armor.center.y = (left.center.y + right.center.y) / 2;

      armors.push_back(armor);
    }
  }
  return armors;
}

//===========【6】两灯条能否组装甲板===============
bool ArmorDetector::isValidArmorPair(const LightBar &left,
                                     const LightBar &right, const size_t i,
                                     const size_t j, DebugData *debug) {

  // 条件1：长度比应该接近1（两个灯条差不多长）
  float lengthRatio = left.length / right.length;
  if (lengthRatio > 1)
    lengthRatio = 1 / lengthRatio; // 确保比值<1
  if (lengthRatio < 0.5) {
    if (debug)
      debug->rejectedPairs.push_back({i, j, lengthRatio, 0, RejectedPair::LengthRatio});
    return false; // 长度差太大
  }

  // 条件2：Y坐标差（垂直方向的偏移）（不好用）
  float yDiff = std::abs(left.center.y - right.center.y);
  float avgLength = (left.length + right.length) / 2;

  // if (yDiff > avgLength * 1.0)
  // {
  //     std::cout << i + 1 << " " << j + 1 << ":
  //     Y坐标差(垂直方向的偏移)超过平均长度: " << yDiff << " " << avgLength <<
  //     "\n"; return false;
  // }

  // 条件3：间距检查
  float distance = std::sqrt(std::pow(left.center.x - right.center.x, 2) +
                             std::pow(left.center.y - right.center.y, 2));
  // 间距应该是灯条长度的1-4倍
  if (distance < avgLength * 1.0 || distance > avgLength * 4.0) {
    if (debug)
      debug->rejectedPairs.push_back({i, j, distance, avgLength, RejectedPair::Distance});
    return false;
  }

  // 条件4：角度差检查（两个灯条应该平行）（不好用）
  /*
  float angleDiff = std::abs((int)(left.angle - right.angle) % 90);
  angleDiff = std::min(angleDiff, 90 - angleDiff);
  if (angleDiff > 25)
  {
      std::cout << i + 1 << " " << j + 1 << ": 角度差超过25°: " << angleDiff <<
  "\n"; return false;
  }*/

  return true;
}

//===========【】主检测函数===============
std::vector<ArmorPlate> ArmorDetector::detect(cv::Mat &image) {
  return detectImpl(image, nullptr);
}

std::vector<ArmorPlate> ArmorDetector::detectImpl(cv::Mat &image, DebugData *debug) {
  // 【1】颜色筛选
  cv::Mat mask = colorFilter(image);

  // 步骤2：查找轮廓
  auto contours = findContours(mask);

  // 步骤3：筛选灯条
  auto lightBars = filterLightBars(contours);

  // 步骤4-6：配对灯条，找出装甲板
  auto armors = matchArmorPlates(lightBars, debug);
  if (debug) {
    debug->mask = mask;
    debug->contours.swap(contours);
    debug->lightBars.swap(lightBars);
  }

  return armors;
}

std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat &bgr) {
  ArmorDetector detector;
  cv::Mat image = bgr.clone();
  auto armors = detector.detect(image);
  // 其中参数 `bgr` 为输入的 BGR
  // 图像，返回值为一个二维数组，第一维表示检测到的装甲板数量，第二维表示每个装甲板的四个顶点坐标。坐标顺序为左上、左下、右下、右上，无检测时返回
  // `{}`。函数实现中无需绘图，同时需要保证能够同时识别红色与蓝色装甲板。
  std::vector<std::vector<cv::Point2i>> result(armors.size());
  for (size_t i = 0; i < armors.size(); ++i) {
    result[i].resize(4);
    const auto &armor = armors[i];
    cv::Point2f leftTop, leftBottom, rightTop, rightBottom;
    armor.left.endpoints(leftTop, leftBottom);
    armor.right.endpoints(rightTop, rightBottom);
    result[i][0] = cv::Point2i(leftTop);     // 左上
    result[i][1] = cv::Point2i(leftBottom);  // 左下
    result[i][2] = cv::Point2i(rightBottom); // 右下
    result[i][3] = cv::Point2i(rightTop);    // 右上
  }
  return result;
}

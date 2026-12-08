#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <vector>

namespace Outliner {

// 轮廓提取结果
struct ContourResult {
    std::vector<std::vector<cv::Point>> contours; // 所有人物的轮廓
    cv::Rect boundingBox;                          // 总边界框
};

// 轮廓参数
struct Parameters {
    double minArea = 500.0;           // 最小轮廓面积（过滤小噪点）
    double smoothEpsilon = 1.0;       // approxPolyDP 平滑参数
    cv::Scalar color{0, 255, 0};     // 轮廓颜色 (BGR) — 默认绿色
    int thickness = 3;                // 轮廓线宽度
};

// 从二值 mask 提取轮廓
// @param mask    二值 mask (CV_8UC1, 0=背景, 255=人物)
// @param params  提取参数
ContourResult extractContours(const cv::Mat& mask,
                               const Parameters& params = Parameters{});

// 在原图上绘制轮廓线
// @param image      原图（会被修改）
// @param contours   轮廓集
// @param color      颜色
// @param thickness  线宽
void drawContours(cv::Mat& image,
                  const std::vector<std::vector<cv::Point>>& contours,
                  const cv::Scalar& color = cv::Scalar(0, 255, 0),
                  int thickness = 3);

// 在 mask 上收缩/扩张轮廓（用于精细调整）
cv::Mat dilateMask(const cv::Mat& mask, int pixels);
cv::Mat erodeMask(const cv::Mat& mask, int pixels);

} // namespace Outliner

#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace BackgroundRemover {

// 背景去除参数
struct Parameters {
    cv::Scalar bgColor{255, 255, 255}; // 替换的背景颜色（默认白色）
    int featherPixels = 0;             // 边缘羽化像素数（0 = 不羽化）
    bool useAlphaChannel = false;      // 是否生成 RGBA（PNG 时可用）
};

// 去除背景：人物保留，背景替换为指定颜色
// @param original  原图 (BGR, CV_8UC3)
// @param mask      二值 mask (CV_8UC1, 0=背景, 255=人物)
// @param params    参数
// @return 背景替换后的图像
cv::Mat remove(const cv::Mat& original, const cv::Mat& mask,
               const Parameters& params = Parameters{});

// 羽化边缘（使人物与背景过渡更自然）
cv::Mat featherEdges(const cv::Mat& mask, int pixels);

// 添加模糊背景效果（替代纯色背景）
cv::Mat blurBackground(const cv::Mat& original, const cv::Mat& mask,
                       int blurKernel = 21);

} // namespace BackgroundRemover

#include "BackgroundRemover.h"

namespace BackgroundRemover {

cv::Mat remove(const cv::Mat& original, const cv::Mat& mask,
               const Parameters& params) {
    if (original.empty() || mask.empty()) return original.clone();

    cv::Mat workMask = mask.clone();

    // 确保 mask 与 original 尺寸一致
    if (workMask.size() != original.size()) {
        cv::resize(workMask, workMask, original.size(), 0, 0, cv::INTER_NEAREST);
    }

    // 边缘羽化
    if (params.featherPixels > 0) {
        workMask = featherEdges(workMask, params.featherPixels);
    }

    // 创建结果图像
    cv::Mat result = cv::Mat(original.size(), original.type(), params.bgColor);

    // 将人物区域复制到结果上
    original.copyTo(result, workMask);

    return result;
}

cv::Mat featherEdges(const cv::Mat& mask, int pixels) {
    if (pixels <= 0) return mask.clone();

    // 对 mask 边缘进行高斯模糊，实现羽化
    cv::Mat blurred;
    cv::GaussianBlur(mask, blurred, cv::Size(pixels * 2 + 1, pixels * 2 + 1), 0);
    return blurred;
}

cv::Mat blurBackground(const cv::Mat& original, const cv::Mat& mask,
                        int blurKernel) {
    if (original.empty() || mask.empty()) return original.clone();

    // 确保 kernel size 为正奇数
    if (blurKernel % 2 == 0) blurKernel += 1;

    cv::Mat workMask = mask.clone();
    if (workMask.size() != original.size()) {
        cv::resize(workMask, workMask, original.size(), 0, 0, cv::INTER_NEAREST);
    }

    // 高斯模糊原图（背景变模糊）
    cv::Mat blurred;
    cv::GaussianBlur(original, blurred, cv::Size(blurKernel, blurKernel), 0);

    // 人物区域保留原图，背景区域使用模糊版本
    cv::Mat result = blurred.clone();
    original.copyTo(result, workMask);

    return result;
}

} // namespace BackgroundRemover

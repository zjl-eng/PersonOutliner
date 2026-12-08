#include "Outliner.h"

namespace Outliner {

ContourResult extractContours(const cv::Mat& mask, const Parameters& params) {
    ContourResult result;

    if (mask.empty()) return result;

    // 确保是二值图
    cv::Mat binary;
    if (mask.channels() > 1) {
        cv::cvtColor(mask, binary, cv::COLOR_BGR2GRAY);
    } else {
        binary = mask.clone();
    }
    cv::threshold(binary, binary, 127, 255, cv::THRESH_BINARY);

    // 查找外部轮廓
    std::vector<std::vector<cv::Point>> allContours;
    cv::findContours(binary, allContours, cv::RETR_EXTERNAL,
                     cv::CHAIN_APPROX_SIMPLE);

    // 过滤小面积 + 平滑
    std::vector<cv::Point> allPoints;
    for (const auto& contour : allContours) {
        double area = cv::contourArea(contour);
        if (area < params.minArea) continue;

        // 轮廓近似平滑
        std::vector<cv::Point> approx;
        cv::approxPolyDP(contour, approx, params.smoothEpsilon, true);
        result.contours.push_back(std::move(approx));

        // 收集所有点用于计算总边界框
        allPoints.insert(allPoints.end(), result.contours.back().begin(),
                         result.contours.back().end());
    }

    if (!allPoints.empty()) {
        result.boundingBox = cv::boundingRect(allPoints);
    }

    return result;
}

void drawContours(cv::Mat& image,
                  const std::vector<std::vector<cv::Point>>& contours,
                  const cv::Scalar& color, int thickness) {
    cv::drawContours(image, contours, -1, color, thickness, cv::LINE_AA);
}

cv::Mat dilateMask(const cv::Mat& mask, int pixels) {
    if (pixels <= 0) return mask.clone();
    cv::Mat kernel = cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(pixels * 2 + 1, pixels * 2 + 1));
    cv::Mat result;
    cv::dilate(mask, result, kernel);
    return result;
}

cv::Mat erodeMask(const cv::Mat& mask, int pixels) {
    if (pixels <= 0) return mask.clone();
    cv::Mat kernel = cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(pixels * 2 + 1, pixels * 2 + 1));
    cv::Mat result;
    cv::erode(mask, result, kernel);
    return result;
}

} // namespace Outliner

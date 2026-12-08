#include "Segmentor.h"

namespace Segmentor {

cv::Mat refineMask(const cv::Mat& rawMask, const Parameters& params) {
    if (rawMask.empty()) return cv::Mat();

    cv::Mat mask = rawMask.clone();

    // 1. 确保是二值图
    if (mask.type() != CV_8UC1) {
        cv::cvtColor(mask, mask, cv::COLOR_BGR2GRAY);
    }
    cv::threshold(mask, mask, 127, 255, cv::THRESH_BINARY);

    // 2. 开运算：去除小噪点
    if (params.morphOpenKernel > 0) {
        cv::Mat kernel = cv::getStructuringElement(
            cv::MORPH_ELLIPSE,
            cv::Size(params.morphOpenKernel, params.morphOpenKernel));
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel,
                         cv::Point(-1, -1), params.morphIterations);
    }

    // 3. 闭运算：填充小孔洞
    if (params.morphCloseKernel > 0) {
        cv::Mat kernel = cv::getStructuringElement(
            cv::MORPH_ELLIPSE,
            cv::Size(params.morphCloseKernel, params.morphCloseKernel));
        cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel,
                         cv::Point(-1, -1), params.morphIterations);
    }

    // 4. 填充内部孔洞
    if (params.fillHoles) {
        mask = fillMaskHoles(mask);
    }

    // 5. 边缘平滑
    if (params.smoothSigma > 0.0f) {
        mask = smoothEdges(mask, params.smoothSigma);
    }

    return mask;
}

cv::Mat smoothEdges(const cv::Mat& mask, float sigma) {
    if (sigma <= 0.0f) return mask.clone();

    // 对 mask 做高斯模糊后重新二值化
    cv::Mat blurred;
    cv::GaussianBlur(mask, blurred, cv::Size(0, 0), sigma);
    cv::Mat result;
    cv::threshold(blurred, result, 127, 255, cv::THRESH_BINARY);
    return result;
}

cv::Mat fillMaskHoles(const cv::Mat& mask) {
    // 使用 flood fill 从边缘填充背景，反转得到填洞后的 mask
    cv::Mat filled = mask.clone();

    // 在 mask 边缘加一圈 0（背景），然后 flood fill
    cv::Mat padded;
    cv::copyMakeBorder(filled, padded, 1, 1, 1, 1,
                       cv::BORDER_CONSTANT, cv::Scalar(0));

    // 从 (0,0) 启动 flood fill，将背景区域填充为 128
    cv::floodFill(padded, cv::Point(0, 0), cv::Scalar(128));

    // 提取 ROI（去掉 padding）
    cv::Mat roi = padded(cv::Rect(1, 1, mask.cols, mask.rows));

    // 背景区域 (128) → 0，人物区域 (255) 不变，孔洞 (0) 变为 255
    cv::Mat result = mask.clone();
    for (int y = 0; y < roi.rows; ++y) {
        const uchar* roiRow = roi.ptr<uchar>(y);
        uchar* resRow = result.ptr<uchar>(y);
        for (int x = 0; x < roi.cols; ++x) {
            if (roiRow[x] != 128 && resRow[x] == 0) {
                resRow[x] = 255;  // 孔洞填充为人物
            }
        }
    }

    return result;
}

cv::Mat removeSmallRegions(const cv::Mat& mask, double minArea) {
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask.clone(), contours, cv::RETR_EXTERNAL,
                     cv::CHAIN_APPROX_SIMPLE);

    cv::Mat result = cv::Mat::zeros(mask.size(), CV_8UC1);
    for (const auto& contour : contours) {
        if (cv::contourArea(contour) >= minArea) {
            cv::drawContours(result,
                std::vector<std::vector<cv::Point>>{contour},
                -1, cv::Scalar(255), cv::FILLED);
        }
    }
    return result;
}

cv::Mat process(const cv::Mat& rawMask, const Parameters& params) {
    cv::Mat mask = refineMask(rawMask, params);
    mask = removeSmallRegions(mask, 500.0);
    return mask;
}

} // namespace Segmentor

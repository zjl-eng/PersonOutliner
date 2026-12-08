#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace Segmentor {

// 后处理参数集（可通过校准优化）
struct Parameters {
    float threshold = 0.5f;           // 二值化阈值 [0, 1]
    int morphOpenKernel = 5;          // 开运算核大小（去除噪点）
    int morphCloseKernel = 7;         // 闭运算核大小（填充孔洞）
    int morphIterations = 2;          // 形态学操作迭代次数
    float smoothSigma = 1.0f;         // 边缘高斯模糊 sigma
    bool fillHoles = true;            // 是否填充内部孔洞
};

// 对二值 mask 进行后处理优化
// @param rawMask     原始二值 mask（CV_8UC1, 0=背景, 255=人物）
// @param params      后处理参数
// @return 优化后的二值 mask
cv::Mat refineMask(const cv::Mat& rawMask, const Parameters& params = Parameters{});

// 对边缘进行平滑处理（高斯模糊 + 重新二值化）
cv::Mat smoothEdges(const cv::Mat& mask, float sigma = 1.0f);

// 填充 mask 中的孔洞
cv::Mat fillMaskHoles(const cv::Mat& mask);

// 移除过小的连通区域
cv::Mat removeSmallRegions(const cv::Mat& mask, double minArea = 500.0);

// 完整后处理管道
cv::Mat process(const cv::Mat& rawMask, const Parameters& params = Parameters{});

} // namespace Segmentor

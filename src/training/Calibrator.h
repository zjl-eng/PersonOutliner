#pragma once

#include <opencv2/core.hpp>

#include <functional>
#include <string>
#include <vector>

namespace Training {

// 校准结果：最优参数集
struct CalibrationResult {
    float bestConfThreshold = 0.5f;
    float bestIouThreshold = 0.45f;
    int bestMorphOpen = 5;
    int bestMorphClose = 7;
    int bestMorphIterations = 2;
    double bestMinContourArea = 500.0;
    double bestAvgIoU = 0.0;

    // 所有测试的参数组合的得分
    struct ScoredEntry {
        float confThreshold;
        float iouThreshold;
        int morphOpen;
        int morphClose;
        int morphIterations;
        double avgIoU;
        int numPairs;
    };
    std::vector<ScoredEntry> allResults;
};

// 校准器：在素材库上搜索最优检测参数
class Calibrator {
public:
    // 推理回调：给定图像和参数，返回二值 mask
    // (cv::Mat image, float conf, float iou) → cv::Mat mask
    using InferFn = std::function<cv::Mat(const cv::Mat&, float, float)>;

    // 后处理回调：给定 raw mask 和后处理参数，返回优化 mask
    using PostProcessFn = std::function<cv::Mat(const cv::Mat&, int, int, int)>;

    Calibrator();

    // 设置推理函数（由 App 层提供）
    void setInferFunction(InferFn fn);

    // 设置后处理函数
    void setPostProcessFunction(PostProcessFn fn);

    // 运行参数网格搜索校准
    // @param originalImages   原始图片列表
    // @param groundTruthMasks 对应的 ground truth mask 列表
    // @param progressCallback 进度回调 (current, total)
    // @return 最优校准结果
    CalibrationResult calibrate(
        const std::vector<cv::Mat>& originalImages,
        const std::vector<cv::Mat>& groundTruthMasks,
        std::function<void(int, int)> progressCallback = nullptr);

    // 计算两个 mask 之间的 IoU
    static double computeIoU(const cv::Mat& maskA, const cv::Mat& maskB);

    // 保存校准结果到 JSON 文件
    static bool saveToJson(const CalibrationResult& result,
                           const std::string& path);

    // 从 JSON 文件加载校准结果
    static CalibrationResult loadFromJson(const std::string& path);

private:
    InferFn m_inferFn;
    PostProcessFn m_postProcessFn;
};

} // namespace Training

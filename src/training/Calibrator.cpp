#include "Calibrator.h"

#include <opencv2/imgproc.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>

namespace Training {

using json = nlohmann::json;

Calibrator::Calibrator() = default;

void Calibrator::setInferFunction(InferFn fn) {
    m_inferFn = std::move(fn);
}

void Calibrator::setPostProcessFunction(PostProcessFn fn) {
    m_postProcessFn = std::move(fn);
}

double Calibrator::computeIoU(const cv::Mat& maskA, const cv::Mat& maskB) {
    if (maskA.empty() || maskB.empty()) return 0.0;

    // 确保尺寸一致
    cv::Mat a, b;
    if (maskA.size() != maskB.size()) {
        cv::resize(maskA, a, maskB.size(), 0, 0, cv::INTER_NEAREST);
        b = maskB;
    } else {
        a = maskA;
        b = maskB;
    }

    // 确保是二值图
    cv::Mat binA, binB;
    cv::threshold(a, binA, 127, 1, cv::THRESH_BINARY);
    cv::threshold(b, binB, 127, 1, cv::THRESH_BINARY);

    cv::Mat intersection, unionMat;
    cv::bitwise_and(binA, binB, intersection);
    cv::bitwise_or(binA, binB, unionMat);

    double interCount = cv::countNonZero(intersection);
    double unionCount = cv::countNonZero(unionMat);

    if (unionCount < 1.0) return 1.0; // 两个都是空的 → 完全一致
    return interCount / unionCount;
}

CalibrationResult Calibrator::calibrate(
    const std::vector<cv::Mat>& originalImages,
    const std::vector<cv::Mat>& groundTruthMasks,
    std::function<void(int, int)> progressCallback) {

    CalibrationResult result;

    if (originalImages.empty() || !m_inferFn) {
        return result;
    }

    // 预筛选有效图片对（空图跳过）
    std::vector<size_t> validIdx;
    validIdx.reserve(originalImages.size());
    for (size_t i = 0; i < originalImages.size(); ++i) {
        if (!originalImages[i].empty() && !groundTruthMasks[i].empty()) {
            validIdx.push_back(i);
        }
    }
    if (validIdx.empty()) return result;

    // 参数搜索网格
    const std::vector<float> confThresholds  = {0.3f, 0.4f, 0.5f, 0.6f, 0.7f};
    const std::vector<float> iouThresholds   = {0.3f, 0.4f, 0.5f, 0.6f};
    const std::vector<int>   morphOpenSizes  = {3, 5, 7};
    const std::vector<int>   morphCloseSizes = {5, 7, 9};
    const std::vector<int>   morphIterationsList = {1, 2};

    const int totalCombos = static_cast<int>(
        confThresholds.size() * iouThresholds.size() *
        morphOpenSizes.size() * morphCloseSizes.size() *
        morphIterationsList.size());

    int comboIdx = 0;

    for (float conf : confThresholds) {
        for (float iou : iouThresholds) {
            // 推理只依赖 (conf, iou)，与形态学参数无关。对每张图只推理一次并缓存，
            // 避免在形态学循环里重复推理（YOLO 前向是耗时大头，约提速 18 倍）。
            std::vector<cv::Mat> rawMasks(validIdx.size());
            for (size_t j = 0; j < validIdx.size(); ++j) {
                rawMasks[j] = m_inferFn(originalImages[validIdx[j]], conf, iou);
            }

            for (int mo : morphOpenSizes) {
                for (int mc : morphCloseSizes) {
                    for (int mi : morphIterationsList) {

                        double totalIoU = 0.0;
                        for (size_t j = 0; j < validIdx.size(); ++j) {
                            cv::Mat refinedMask = rawMasks[j];
                            if (m_postProcessFn) {
                                refinedMask = m_postProcessFn(rawMasks[j], mo, mc, mi);
                            }
                            totalIoU += computeIoU(refinedMask, groundTruthMasks[validIdx[j]]);
                        }

                        double avgIoU = totalIoU / static_cast<double>(validIdx.size());

                        CalibrationResult::ScoredEntry entry;
                        entry.confThreshold = conf;
                        entry.iouThreshold = iou;
                        entry.morphOpen = mo;
                        entry.morphClose = mc;
                        entry.morphIterations = mi;
                        entry.avgIoU = avgIoU;
                        entry.numPairs = static_cast<int>(validIdx.size());
                        result.allResults.push_back(entry);

                        if (avgIoU > result.bestAvgIoU) {
                            result.bestAvgIoU = avgIoU;
                            result.bestConfThreshold = conf;
                            result.bestIouThreshold = iou;
                            result.bestMorphOpen = mo;
                            result.bestMorphClose = mc;
                            result.bestMorphIterations = mi;
                        }

                        ++comboIdx;
                        if (progressCallback) {
                            progressCallback(comboIdx, totalCombos);
                        }
                    }
                }
            }
        }
    }

    // 按平均 IoU 降序排序
    std::sort(result.allResults.begin(), result.allResults.end(),
              [](const auto& a, const auto& b) { return a.avgIoU > b.avgIoU; });

    return result;
}

bool Calibrator::saveToJson(const CalibrationResult& result,
                             const std::string& path) {
    try {
        json j;
        j["bestConfThreshold"] = result.bestConfThreshold;
        j["bestIouThreshold"] = result.bestIouThreshold;
        j["bestMorphOpen"] = result.bestMorphOpen;
        j["bestMorphClose"] = result.bestMorphClose;
        j["bestMorphIterations"] = result.bestMorphIterations;
        j["bestMinContourArea"] = result.bestMinContourArea;
        j["bestAvgIoU"] = result.bestAvgIoU;

        json resultsArray = json::array();
        for (const auto& entry : result.allResults) {
            json e;
            e["confThreshold"] = entry.confThreshold;
            e["iouThreshold"] = entry.iouThreshold;
            e["morphOpen"] = entry.morphOpen;
            e["morphClose"] = entry.morphClose;
            e["morphIterations"] = entry.morphIterations;
            e["avgIoU"] = entry.avgIoU;
            e["numPairs"] = entry.numPairs;
            resultsArray.push_back(e);
        }
        j["allResults"] = resultsArray;

        std::ofstream file(path);
        if (!file.is_open()) return false;
        file << j.dump(2);
        return true;
    } catch (...) {
        return false;
    }
}

CalibrationResult Calibrator::loadFromJson(const std::string& path) {
    CalibrationResult result;
    try {
        std::ifstream file(path);
        if (!file.is_open()) return result;

        json j = json::parse(file);

        if (j.contains("bestConfThreshold"))
            result.bestConfThreshold = j["bestConfThreshold"].get<float>();
        if (j.contains("bestIouThreshold"))
            result.bestIouThreshold = j["bestIouThreshold"].get<float>();
        if (j.contains("bestMorphOpen"))
            result.bestMorphOpen = j["bestMorphOpen"].get<int>();
        if (j.contains("bestMorphClose"))
            result.bestMorphClose = j["bestMorphClose"].get<int>();
        if (j.contains("bestMorphIterations"))
            result.bestMorphIterations = j["bestMorphIterations"].get<int>();
        if (j.contains("bestMinContourArea"))
            result.bestMinContourArea = j["bestMinContourArea"].get<double>();
        if (j.contains("bestAvgIoU"))
            result.bestAvgIoU = j["bestAvgIoU"].get<double>();

    } catch (...) {
        // 加载失败时返回默认值
    }
    return result;
}

} // namespace Training

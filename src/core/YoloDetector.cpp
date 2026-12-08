#include "YoloDetector.h"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace YoloDetector {

// =====================================================================
// 辅助函数
// =====================================================================

namespace {

float sigmoid(float x) {
    return 1.0f / (1.0f + std::exp(-x));
}

float computeIoU(const cv::Rect2f& a, const cv::Rect2f& b) {
    float x1 = std::max(a.x, b.x);
    float y1 = std::max(a.y, b.y);
    float x2 = std::min(a.x + a.width, b.x + b.width);
    float y2 = std::min(a.y + a.height, b.y + b.height);
    float interW = std::max(0.0f, x2 - x1);
    float interH = std::max(0.0f, y2 - y1);
    float interArea = interW * interH;
    if (interArea <= 0.0f) return 0.0f;
    float areaA = a.width * a.height;
    float areaB = b.width * b.height;
    float unionArea = areaA + areaB - interArea;
    return (unionArea > 0.0f) ? interArea / unionArea : 0.0f;
}

} // anonymous namespace

// =====================================================================
// Engine 实现
// =====================================================================

Engine::Engine() = default;
Engine::~Engine() = default;

bool Engine::loadModel(const std::string& onnxPath, std::string& errorMsg,
                       ModelType modelType) {
    try {
        m_net = cv::dnn::readNetFromONNX(onnxPath);

        // 优先使用 CPU，确保可移植性
        m_net.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
        m_net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);

        // 打印可用层信息用于调试
        // 设置为 YOLOv8-seg 标准参数（跳过启动时的 test forward，避免 OpenCV DNN 兼容问题）
        m_modelInfo.inputSize = cv::Size(640, 640);
        m_modelInfo.numClasses = 80;
        m_modelInfo.numMaskCoeffs = 32;
        m_modelInfo.hasMask = true;
        m_modelInfo.maskProtoSize = cv::Size(160, 160);
        m_modelInfo.type = ModelType::YOLOv8_Seg;
        m_inputSize = cv::Size(640, 640);

        m_loaded = true;
        return true;

    } catch (const cv::Exception& e) {
        m_loaded = false;
        errorMsg = std::string("模型加载失败: ") + e.what() +
                   u8"\n请确认 ONNX 模型文件完整且格式正确。";
        return false;
    }
}

bool Engine::isLoaded() const {
    return m_loaded;
}

const ModelInfo& Engine::getModelInfo() const {
    return m_modelInfo;
}

cv::Mat Engine::preprocess(const cv::Mat& image) {
    // Letterbox：保持宽高比缩放 + 填充
    float scaleX = static_cast<float>(m_inputSize.width) / image.cols;
    float scaleY = static_cast<float>(m_inputSize.height) / image.rows;
    float scaleVal = std::min(scaleX, scaleY);

    int newW = static_cast<int>(image.cols * scaleVal);
    int newH = static_cast<int>(image.rows * scaleVal);
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(newW, newH), 0, 0, cv::INTER_LINEAR);

    int padW = m_inputSize.width - newW;
    int padH = m_inputSize.height - newH;
    cv::Mat padded;
    cv::copyMakeBorder(resized, padded,
                       padH / 2, padH - padH / 2,
                       padW / 2, padW - padW / 2,
                       cv::BORDER_CONSTANT, cv::Scalar(114, 114, 114));

    // BGR → RGB + 归一化
    cv::Mat blob = cv::dnn::blobFromImage(
        padded, m_scale, m_inputSize, m_mean, m_swapRB, false);
    return blob;
}

std::vector<Detection> Engine::detect(const cv::Mat& image,
                                       float confThreshold,
                                       float iouThreshold) {
    std::vector<Detection> results;

    if (!m_loaded || image.empty()) return results;

    // 预处理
    cv::Mat blob = preprocess(image);
    m_net.setInput(blob);

    // 前向传播
    std::vector<cv::String> outNames = m_net.getUnconnectedOutLayersNames();
    std::vector<cv::Mat> outputs;
    m_net.forward(outputs, outNames);

    if (outputs.empty()) return results;

    // 缓存 mask prototypes（供 generateMask 使用）
    m_cachedImageSize = image.size();
    m_cachedProto.release();
    if (m_modelInfo.hasMask && outputs.size() >= 2) {
        // 找到 mask prototype 输出（dims==4 的那个）
        for (size_t i = 1; i < outputs.size(); ++i) {
            if (outputs[i].dims == 4) {
                m_cachedProto = outputs[i].clone();
                break;
            }
        }
    }

    // 后处理
    results = postprocess(outputs, image.size(), confThreshold, iouThreshold);

    // 只保留 person 类
    results.erase(std::remove_if(results.begin(), results.end(),
        [](const Detection& d) { return d.classId != 0; }),
        results.end());

    return results;
}

std::vector<Detection> Engine::postprocess(
    const std::vector<cv::Mat>& outputs, const cv::Size& originalSize,
    float confThreshold, float iouThreshold) {

    std::vector<Detection> detections;
    const cv::Mat& output0 = outputs[0];  // [1, N, P]

    int numChannels = output0.size[1];
    int numPredictions = output0.size[2];
    int numClasses = m_modelInfo.numClasses;
    int numMaskCoeffs = m_modelInfo.numMaskCoeffs;

    const float* data = output0.ptr<float>();
    int imgW = originalSize.width;
    int imgH = originalSize.height;
    float inputW = static_cast<float>(m_inputSize.width);
    float inputH = static_cast<float>(m_inputSize.height);

    // 计算 letterbox 缩放和填充（必须与 preprocess 一致）
    float scaleVal = std::min(inputW / imgW, inputH / imgH);
    float scaledW = imgW * scaleVal;
    float scaledH = imgH * scaleVal;
    float padX = (inputW - scaledW) * 0.5f;
    float padY = (inputH - scaledH) * 0.5f;

    for (int p = 0; p < numPredictions; ++p) {
        float cx = data[0 * numPredictions + p];
        float cy = data[1 * numPredictions + p];
        float w  = data[2 * numPredictions + p];
        float h  = data[3 * numPredictions + p];

        // 从 letterbox 坐标转换回原图坐标
        cx = (cx - padX) / scaleVal;
        cy = (cy - padY) / scaleVal;
        w  = w / scaleVal;
        h  = h / scaleVal;

        // 找出最大类别分数
        float maxScore = 0.0f;
        int bestClass = 0;
        for (int c = 0; c < numClasses; ++c) {
            float score = sigmoid(data[(4 + c) * numPredictions + p]);
            if (score > maxScore) {
                maxScore = score;
                bestClass = c;
            }
        }

        if (maxScore < confThreshold) continue;

        // Convert xywh to xyxy pixel coordinates
        float x1 = cx - w * 0.5f;
        float y1 = cy - h * 0.5f;
        float x2 = cx + w * 0.5f;
        float y2 = cy + h * 0.5f;

        x1 = std::max(0.0f, std::min(x1, static_cast<float>(imgW - 1)));
        y1 = std::max(0.0f, std::min(y1, static_cast<float>(imgH - 1)));
        x2 = std::max(0.0f, std::min(x2, static_cast<float>(imgW)));
        y2 = std::max(0.0f, std::min(y2, static_cast<float>(imgH)));

        Detection det;
        det.classId = bestClass;
        det.confidence = maxScore;
        det.bbox = cv::Rect2f(x1, y1, x2 - x1, y2 - y1);

        // 提取 mask 系数
        if (numMaskCoeffs > 0) {
            det.maskCoeffs.resize(numMaskCoeffs);
            for (int m = 0; m < numMaskCoeffs; ++m) {
                det.maskCoeffs[m] = data[(4 + numClasses + m) * numPredictions + p];
            }
        }

        if (det.bbox.width > 1.0f && det.bbox.height > 1.0f) {
            detections.push_back(std::move(det));
        }
    }

    // NMS
    std::vector<int> keepIndices = nms(detections, iouThreshold);
    std::vector<Detection> filtered;
    filtered.reserve(keepIndices.size());
    for (int idx : keepIndices) {
        filtered.push_back(detections[idx]);
    }

    return filtered;
}

std::vector<int> Engine::nms(const std::vector<Detection>& detections,
                              float iouThreshold) {
    int n = static_cast<int>(detections.size());
    std::vector<int> indices;

    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
        [&](int a, int b) {
            return detections[a].confidence > detections[b].confidence;
        });

    std::vector<bool> suppressed(n, false);

    for (int i = 0; i < n; ++i) {
        int idx = order[i];
        if (suppressed[idx]) continue;
        indices.push_back(idx);

        for (int j = i + 1; j < n; ++j) {
            int otherIdx = order[j];
            if (suppressed[otherIdx]) continue;
            if (computeIoU(detections[idx].bbox,
                           detections[otherIdx].bbox) > iouThreshold) {
                suppressed[otherIdx] = true;
            }
        }
    }

    return indices;
}

cv::Mat Engine::generateMask(const cv::Size& imageSize,
                              const std::vector<Detection>& detections) {
    cv::Mat finalMask = cv::Mat::zeros(imageSize, CV_8UC1);

    if (detections.empty() || !m_modelInfo.hasMask || m_cachedProto.empty()) {
        return finalMask;
    }

    int protoH = m_modelInfo.maskProtoSize.height;
    int protoW = m_modelInfo.maskProtoSize.width;
    int numMaskCoeffs = m_modelInfo.numMaskCoeffs;

    // 对每个检测结果，计算其单独的 mask
    for (const auto& det : detections) {
        if (det.maskCoeffs.size() != static_cast<size_t>(numMaskCoeffs)) {
            continue;
        }

        // 计算该检测的 mask: sum(prototype[k] * coeff[k])
        cv::Mat personMask(protoH, protoW, CV_32FC1, 0.0f);
        for (int k = 0; k < numMaskCoeffs; ++k) {
            // m_cachedProto: [1, C, H, W] at (0, k, y, x)
            for (int y = 0; y < protoH; ++y) {
                const float* protoRow = m_cachedProto.ptr<float>(0, k, y);
                float* maskRow = personMask.ptr<float>(y);
                float coeff = det.maskCoeffs[k];
                for (int x = 0; x < protoW; ++x) {
                    maskRow[x] += protoRow[x] * coeff;
                }
            }
        }

        // mask = sigmoid( Σ prototype[k] * coeff[k] )，得到 [0,1] 概率图
        for (int y = 0; y < protoH; ++y) {
            float* row = personMask.ptr<float>(y);
            for (int x = 0; x < protoW; ++x) {
                row[x] = sigmoid(row[x]);
            }
        }

        // Resize mask 到检测框大小
        int bx = static_cast<int>(det.bbox.x);
        int by = static_cast<int>(det.bbox.y);
        int bw = static_cast<int>(det.bbox.width);
        int bh = static_cast<int>(det.bbox.height);

        // 确保在图像范围内
        bx = std::max(0, bx);
        by = std::max(0, by);
        bw = std::min(bw, imageSize.width - bx);
        bh = std::min(bh, imageSize.height - by);

        if (bw <= 0 || bh <= 0) continue;

        cv::Mat roiMask;
        cv::resize(personMask, roiMask, cv::Size(bw, bh), 0, 0, cv::INTER_LINEAR);

        // 二值化并贴到最终 mask 上
        cv::Mat roiBin;
        cv::threshold(roiMask, roiBin, 0.5, 255, cv::THRESH_BINARY);
        roiBin.convertTo(roiBin, CV_8UC1);

        cv::Mat roi = finalMask(cv::Rect(bx, by, bw, bh));
        cv::bitwise_or(roi, roiBin, roi);
    }

    return finalMask;
}

} // namespace YoloDetector

#pragma once

#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <string>
#include <vector>

namespace YoloDetector {

// 单个检测结果
struct Detection {
    int classId = 0;                  // 类别 ID（person = 0 for COCO）
    float confidence = 0.0f;          // 置信度 [0, 1]
    cv::Rect2f bbox;                  // 边界框（像素坐标，原图尺度）
    std::vector<float> maskCoeffs;    // mask 系数（32维，仅分割模型有）
};

// YOLO 模型类型
enum class ModelType {
    YOLOv8_Seg,     // YOLOv8-seg ONNX (has mask output)
    YOLOv11_Seg,    // YOLOv11-seg ONNX (has mask output)
    YOLOv8_Det,     // YOLOv8 检测版（无分割）
    AutoDetect      // 自动检测
};

// 模型信息
struct ModelInfo {
    ModelType type = ModelType::AutoDetect;
    cv::Size inputSize{640, 640};   // 模型输入尺寸
    int numClasses = 80;            // 类别数
    int numMaskCoeffs = 0;          // mask 系数维度（0 = 无分割）
    bool hasMask = false;           // 是否支持分割
    cv::Size maskProtoSize{160, 160}; // mask prototype 尺寸
};

class Engine {
public:
    Engine();
    ~Engine();

    // 加载 ONNX 模型。成功返回 true，失败时 errorMsg 包含中文错误信息。
    bool loadModel(const std::string& onnxPath, std::string& errorMsg,
                   ModelType modelType = ModelType::AutoDetect);

    // 模型是否加载成功
    bool isLoaded() const;

    // 获取模型信息
    const ModelInfo& getModelInfo() const;

    // 执行推理，检测图片中的人物
    // @param image        输入图片 (BGR, 任意尺寸)
    // @param confThreshold 置信度阈值 [0, 1]
    // @param iouThreshold  NMS IoU 阈值 [0, 1]
    // @return 检测到的人物列表
    std::vector<Detection> detect(const cv::Mat& image,
                                  float confThreshold = 0.5f,
                                  float iouThreshold = 0.45f);

    // 为上次 detect() 的检测结果生成二值分割 mask
    // 必须在 detect() 之后调用，使用缓存的 mask prototypes。
    // @param imageSize    原图尺寸
    // @param detections   检测结果列表
    // @return 单通道二值 mask (CV_8UC1, 0=背景, 255=人物)
    cv::Mat generateMask(const cv::Size& imageSize,
                         const std::vector<Detection>& detections);

private:
    // 预处理：resize + 归一化
    cv::Mat preprocess(const cv::Mat& image);

    // 后处理：解析输出张量
    std::vector<Detection> postprocess(const std::vector<cv::Mat>& outputs,
                                       const cv::Size& originalSize,
                                       float confThreshold, float iouThreshold);

    // NMS (Non-Maximum Suppression)
    static std::vector<int> nms(const std::vector<Detection>& detections,
                                float iouThreshold);

    cv::dnn::Net m_net;
    ModelInfo m_modelInfo;
    bool m_loaded = false;

    // 预处理参数
    cv::Size m_inputSize{640, 640};
    float m_scale = 1.0f / 255.0f;
    cv::Scalar m_mean{0.0, 0.0, 0.0};
    bool m_swapRB = true;  // BGR → RGB

    // 缓存最近一次推理的 mask prototypes（用于 generateMask）
    cv::Mat m_cachedProto;  // [1, 32, 160, 160] or similar
    cv::Size m_cachedImageSize;  // 上次推理的原图尺寸
};

} // namespace YoloDetector

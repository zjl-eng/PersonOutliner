#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <imgui.h>

#include <functional>
#include <string>

namespace FeedbackDialog {

// 画笔模式
enum class BrushMode {
    Add,       // 添加人物区域（涂白）
    Remove     // 移除人物区域（涂黑）
};

// 反馈记录
struct FeedbackRecord {
    std::string timestamp;
    std::string originalImagePath;
    cv::Mat originalMask;       // 原始检测 mask
    cv::Mat correctedMask;      // 用户修正后 mask
    std::string notes;           // 用户备注（中文）
};

// 反馈对话框状态
struct State {
    bool isOpen = false;

    // 图像数据
    cv::Mat originalImage;
    cv::Mat originalMask;
    cv::Mat correctedMask;
    std::string imagePath;

    // 画笔
    BrushMode brushMode = BrushMode::Add;
    int brushSize = 10;
    float displayZoom = 1.0f;
    ImVec2 panOffset{0, 0};

    // 备注
    char notesBuffer[512] = {};

    // 回调
    using SaveCallback = std::function<void(const FeedbackRecord&)>;
    SaveCallback onSave;
};

// 渲染反馈对话框（在 ImGui 帧内调用）
// @param state      对话框状态
void render(State& state);

// 打开反馈对话框
// @param state      对话框状态（会重置）
// @param original   原图
// @param mask       当前检测 mask
// @param imagePath  图片路径
void open(State& state, const cv::Mat& original, const cv::Mat& mask,
          const std::string& imagePath);

} // namespace FeedbackDialog

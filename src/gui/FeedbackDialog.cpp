#include "FeedbackDialog.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace FeedbackDialog {

// =====================================================================
// 辅助函数
// =====================================================================
namespace {

std::string nowString() {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d%02d%02d_%02d%02d%02d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                  tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;
}

} // anonymous namespace

// =====================================================================
void open(State& state, const cv::Mat& original, const cv::Mat& mask,
          const std::string& imagePath) {
    state = State{}; // 重置
    state.isOpen = true;
    state.originalImage = original.clone();
    state.originalMask = mask.clone();
    state.correctedMask = mask.clone();
    state.imagePath = imagePath;
    state.displayZoom = 1.0f;
    state.panOffset = ImVec2(0, 0);
    state.brushSize = 10;
    state.brushMode = BrushMode::Add;
    std::memset(state.notesBuffer, 0, sizeof(state.notesBuffer));
}

void render(State& state) {
    if (!state.isOpen) return;

    ImGui::SetNextWindowSize(ImVec2(900, 650), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_None |
        ImGuiWindowFlags_MenuBar;

    if (!ImGui::Begin(u8"意见反馈 - 手动修正", &state.isOpen, flags)) {
        ImGui::End();
        return;
    }

    // === 菜单栏 ===
    if (ImGui::BeginMenuBar()) {
        ImGui::Text(u8"画笔大小: %d px", state.brushSize);
        ImGui::SameLine();
        if (ImGui::SmallButton(u8"-")) state.brushSize = std::max(1, state.brushSize - 2);
        ImGui::SameLine();
        if (ImGui::SmallButton(u8"+")) state.brushSize = std::min(100, state.brushSize + 2);
        ImGui::SameLine(ImGui::GetWindowWidth() - 160);

        if (ImGui::SmallButton(u8"撤销全部")) {
            state.correctedMask = state.originalMask.clone();
        }
        ImGui::EndMenuBar();
    }

    // 左右分栏布局
    float leftWidth = ImGui::GetContentRegionAvail().x * 0.65f;
    float rightWidth = ImGui::GetContentRegionAvail().x - leftWidth - 8;

    // === 左侧：绘制区域 ===
    ImGui::BeginChild(u8"##DrawArea", ImVec2(leftWidth, 0), 1 /*ImGuiChildFlags_Border*/);

    // 创建一个可绘制画布
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();

    // 背景：显示原图
    if (!state.originalImage.empty()) {
        // 这里展示一个简化的绘制界面
        // 实际上需要将 cv::Mat 转换为 OpenGL 纹理才能在 ImGui 中显示
        // 简化版：显示状态文本
        ImGui::TextWrapped(u8"【绘制区域】\n\n在此区域按住鼠标左键绘制，修正人物轮廓。\n\n"
                          u8"• 红色半透明 = 原始检测 mask\n"
                          u8"• 绿色 = 添加区域\n"
                          u8"• 红色 = 移除区域\n\n"
                          u8"当前画笔: %s | 大小: %d px",
                          state.brushMode == BrushMode::Add ? u8"添加(绿)" : u8"移除(红)",
                          state.brushSize);

        // 显示 mask 信息
        if (!state.correctedMask.empty()) {
            int totalPerson = cv::countNonZero(state.correctedMask);
            int totalPixels = state.correctedMask.total();
            float percent = 100.0f * totalPerson / totalPixels;
            ImGui::Text(u8"人物像素占比: %.1f%% (%d / %d)",
                        percent, totalPerson, totalPixels);
        }
    }

    ImGui::EndChild();

    // === 右侧：控制面板 ===
    ImGui::SameLine();
    ImGui::BeginChild(u8"##FeedbackControls", ImVec2(rightWidth, 0), 1 /*ImGuiChildFlags_Border*/);

    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), u8"画笔工具");
    ImGui::Separator();

    // 画笔模式
    if (ImGui::RadioButton(u8"🟢 添加人物区域",
                           state.brushMode == BrushMode::Add)) {
        state.brushMode = BrushMode::Add;
    }
    ImGui::SetItemTooltip(u8"涂抹以添加未被检测到的人物区域");

    if (ImGui::RadioButton(u8"🔴 移除人物区域",
                           state.brushMode == BrushMode::Remove)) {
        state.brushMode = BrushMode::Remove;
    }
    ImGui::SetItemTooltip(u8"涂抹以移除误检测的背景区域");

    ImGui::Separator();
    ImGui::Text(u8"画笔大小");
    ImGui::SliderInt(u8"##BrushSizeSlider", &state.brushSize, 1, 80);

    ImGui::Separator();
    ImGui::Text(u8"快捷操作");
    if (ImGui::Button(u8"全部填充为人物", ImVec2(-1, 0))) {
        state.correctedMask = cv::Mat(state.correctedMask.size(), CV_8UC1, cv::Scalar(255));
    }
    if (ImGui::Button(u8"全部清除", ImVec2(-1, 0))) {
        state.correctedMask = cv::Mat::zeros(state.correctedMask.size(), CV_8UC1);
    }
    if (ImGui::Button(u8"恢复到原始检测", ImVec2(-1, 0))) {
        state.correctedMask = state.originalMask.clone();
    }

    ImGui::Separator();
    ImGui::Text(u8"备注说明");
    ImGui::PushItemWidth(-1);
    ImGui::InputTextMultiline(u8"##Notes", state.notesBuffer,
                              sizeof(state.notesBuffer),
                              ImVec2(-1, 60));
    ImGui::SetItemTooltip(u8"请描述哪里不满意以及期望的改进效果");
    ImGui::PopItemWidth();

    ImGui::Separator();

    // 保存按钮
    ImVec2 btnSize(-1, 40);
    if (ImGui::Button(u8"💾  保存反馈", btnSize)) {
        if (state.onSave && !state.correctedMask.empty()) {
            FeedbackRecord record;
            record.timestamp = nowString();
            record.originalImagePath = state.imagePath;
            record.originalMask = state.originalMask.clone();
            record.correctedMask = state.correctedMask.clone();
            record.notes = std::string(state.notesBuffer);
            state.onSave(record);
        }
        state.isOpen = false;
    }

    if (ImGui::Button(u8"取消", ImVec2(-1, 0))) {
        state.isOpen = false;
    }

    ImGui::EndChild();

    ImGui::End(); // 主窗口
}

} // namespace FeedbackDialog

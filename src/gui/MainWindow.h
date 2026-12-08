#pragma once

#include <opencv2/core.hpp>

#include <GLFW/glfw3.h>
#include <imgui.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

// 应用状态
enum class AppMode {
    Training,   // 训练模式（素材库校准）
    Inference   // 使用模式（人物勾选）
};

enum class ViewMode {
    Original,       // 显示原图
    Outlined,       // 显示轮廓叠加图
    BackgroundRemoved, // 显示背景去除图
    Comparison      // 左右对比
};

// 日志条目
struct LogEntry {
    std::string timestamp;
    std::string message;
    ImVec4 color{1.0f, 1.0f, 1.0f, 1.0f}; // 默认白色
};

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    // 初始化窗口和 ImGui。返回 false 表示失败。
    bool initialize(const std::string& title, int width, int height);

    // 运行主循环
    void run();

    // 关闭窗口
    void close();

    // === 回调设置 ===
    // 用户点击"导入图片"
    using ImportCallback = std::function<std::vector<std::string>()>;
    void setImportCallback(ImportCallback cb);

    // 用户点击"开始检测"
    using DetectCallback = std::function<void()>;
    void setDetectCallback(DetectCallback cb);

    // 用户点击"导出结果"
    using ExportCallback = std::function<void()>;
    void setExportCallback(ExportCallback cb);

    // 用户点击"开始校准"
    using CalibrateCallback = std::function<void()>;
    void setCalibrateCallback(CalibrateCallback cb);

    // 用户点击"意见反馈"
    using FeedbackCallback = std::function<void()>;
    void setFeedbackCallback(FeedbackCallback cb);

    // === 数据设置接口 ===
    void setOriginalImage(const cv::Mat& image);
    void setOutlinedImage(const cv::Mat& image);
    void setBackgroundRemovedImage(const cv::Mat& image);
    void setMask(const cv::Mat& mask);

    // === 状态获取 ===
    AppMode getMode() const;
    ViewMode getViewMode() const;
    bool isOutliningEnabled() const;
    bool isBackgroundRemovalEnabled() const;
    float getSensitivity() const;
    int getOutlineThickness() const;
    bool isPersonDetected() const;
    int getPersonCount() const;

    // === 日志 ===
    void addLog(const std::string& message, const ImVec4& color = ImVec4(1, 1, 1, 1));
    void addLogInfo(const std::string& message);
    void addLogSuccess(const std::string& message);
    void addLogError(const std::string& message);

    // === 用户消息 ===
    void showInfoDialog(const std::string& title, const std::string& message);
    void showErrorDialog(const std::string& title, const std::string& message);

    // === 启动画面（模型加载前调用） ===
    void showSplash(const std::string& message);

    // === 结果计数 ===
    void setPersonCount(int count);
    void setProcessingProgress(float progress); // [0, 1], -1 = 隐藏

private:
    // ImGui 帧渲染
    void render();

    // 渲染菜单栏
    void renderMenuBar();

    // 渲染控制面板
    void renderControlPanel();

    // 渲染图像显示区域
    void renderImagePanel();

    // 渲染日志区域
    void renderLogPanel();

    // 渲染状态栏
    void renderStatusBar();

    // 渲染弹出对话框
    void renderDialogs();

    // OpenGL 纹理管理
    GLuint createGLTexture(const cv::Mat& image);
    void updateGLTexture(GLuint texId, const cv::Mat& image);
    void deleteGLTexture(GLuint texId);
    // 设置纹理：图片尺寸变化时重建纹理，避免 glTexSubImage2D 尺寸不匹配
    void updateTexture(GLuint& tex, cv::Size& texSize, const cv::Mat& image);

    // 加载中文字体
    bool loadChineseFont();

    GLFWwindow* m_window = nullptr;
    std::string m_title;
    int m_windowWidth = 1280;
    int m_windowHeight = 800;

    // 应用状态
    AppMode m_mode = AppMode::Inference;
    ViewMode m_viewMode = ViewMode::Outlined;
    bool m_outliningEnabled = true;
    bool m_backgroundRemovalEnabled = true;
    float m_sensitivity = 0.5f;      // 置信度阈值
    int m_outlineThickness = 3;
    bool m_personDetected = false;
    int m_personCount = 0;
    float m_progress = -1.0f;         // -1 = 隐藏

    // 图像数据
    cv::Mat m_originalImage;
    cv::Mat m_outlinedImage;
    cv::Mat m_bgRemovedImage;
    cv::Mat m_mask;

    // OpenGL 纹理 ID
    GLuint m_texOriginal = 0;
    GLuint m_texOutlined = 0;
    GLuint m_texBgRemoved = 0;

    // 纹理对应的图像尺寸（用于判断是否需要重建纹理）
    cv::Size m_texOriginalSize;
    cv::Size m_texOutlinedSize;
    cv::Size m_texBgRemovedSize;

    // 状态
    bool m_showOriginal = false;      // Ctrl 按下时临时显示原图
    bool m_needsTextureUpdate = true;
    ImVec2 m_imageDisplaySize{640, 480};

    // 日志
    std::vector<LogEntry> m_logs;
    static constexpr int MAX_LOG_ENTRIES = 200;

    // 待显示的对话框
    struct DialogInfo {
        std::string title;
        std::string message;
        bool isError = false;
    };
    std::vector<DialogInfo> m_pendingDialogs;

    // 文件浏览器状态
    std::string m_currentPath;
    std::vector<std::string> m_selectedFiles;

    // 回调
    ImportCallback m_importCallback;
    DetectCallback m_detectCallback;
    ExportCallback m_exportCallback;
    CalibrateCallback m_calibrateCallback;
    FeedbackCallback m_feedbackCallback;

    // 文件选择对话框
    bool m_fileDialogOpen = false;
};

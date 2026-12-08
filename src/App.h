#pragma once

#include <opencv2/core.hpp>

#include "gui/FeedbackDialog.h"

#include <memory>
#include <string>
#include <thread>
#include <vector>

// 前向声明
namespace YoloDetector { class Engine; }
class MainWindow;
namespace FeedbackDialog { struct State; struct FeedbackRecord; }
namespace Training {
    class DataManager;
    class Calibrator;
    struct CalibrationResult;
}

class App {
public:
    App();
    ~App();

    // 初始化应用程序。返回 false 表示失败。
    bool initialize(const std::string& modelPath);

    // 运行主循环
    void run();

private:
    // === 回调：由 GUI 触发 ===
    std::vector<std::string> onImportImage();
    void onDetect();
    void onExport();
    void onCalibrate();
    void onFeedback();
    void onFeedbackSave(const FeedbackDialog::FeedbackRecord& record);

    // === 内部辅助 ===
    void processDetection(const cv::Mat& image);
    void performCalibration();

    // === 核心组件 ===
    std::unique_ptr<YoloDetector::Engine> m_yoloEngine;
    std::unique_ptr<MainWindow> m_window;

    // === 训练组件 ===
    std::unique_ptr<Training::DataManager> m_dataManager;
    std::unique_ptr<Training::Calibrator> m_calibrator;

    // === 校准参数（运行时使用） ===
    float m_confThreshold = 0.5f;
    float m_iouThreshold = 0.45f;
    int m_morphOpen = 5;
    int m_morphClose = 7;
    int m_morphIterations = 2;

    // === 状态 ===
    std::string m_currentImagePath;
    cv::Mat m_currentImage;
    cv::Mat m_currentMask;
    cv::Mat m_outlinedResult;
    cv::Mat m_bgRemovedResult;

    FeedbackDialog::State m_feedbackState;
    bool m_feedbackStateInit = false;

    std::string m_modelPath;
    std::string m_baseDir;
};

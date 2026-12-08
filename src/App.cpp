#include "App.h"

#include "core/YoloDetector.h"
#include "core/Segmentor.h"
#include "core/Outliner.h"
#include "core/BackgroundRemover.h"
#include "core/ImageUtils.h"
#include "gui/MainWindow.h"
#include "gui/FeedbackDialog.h"
#include "training/DataManager.h"
#include "training/Calibrator.h"
#include "export/ExportManager.h"

#include <imgui.h>  // for ImVec4 color in addLog

#include <iostream>
#include <filesystem>

// 原生文件对话框
#ifdef _WIN32
#include <windows.h>
#include <shobjidl.h>
#else
// Linux/Mac 用小工具
#endif

// =====================================================================
// 辅助：原生文件选择对话框
// =====================================================================
#ifdef _WIN32
static std::vector<std::string> openFileDialog(const char* filter,
                                                bool multiSelect = true) {
    std::vector<std::string> result;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr)) return result;

    IFileOpenDialog* pFileOpen = nullptr;
    hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL,
                          IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
    if (SUCCEEDED(hr)) {
        pFileOpen->SetOptions(FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);

        // 设置文件类型过滤
        COMDLG_FILTERSPEC rgSpec[] = {
            { L"图片文件 (*.jpg;*.jpeg;*.png;*.bmp)", L"*.jpg;*.jpeg;*.png;*.bmp" },
            { L"所有文件 (*.*)", L"*.*" },
        };
        pFileOpen->SetFileTypes(2, rgSpec);

        hr = pFileOpen->Show(nullptr);
        if (SUCCEEDED(hr)) {
            IShellItemArray* pItems = nullptr;
            hr = pFileOpen->GetResults(&pItems);
            if (SUCCEEDED(hr)) {
                DWORD count = 0;
                pItems->GetCount(&count);
                for (DWORD i = 0; i < count; ++i) {
                    IShellItem* pItem = nullptr;
                    hr = pItems->GetItemAt(i, &pItem);
                    if (SUCCEEDED(hr)) {
                        PWSTR pszFilePath = nullptr;
                        hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath);
                        if (SUCCEEDED(hr)) {
                            // 宽字符 → UTF-8
                            int len = WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1,
                                                          nullptr, 0, nullptr, nullptr);
                            std::string utf8Path(len - 1, 0);
                            WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1,
                                                &utf8Path[0], len, nullptr, nullptr);
                            result.push_back(utf8Path);
                            CoTaskMemFree(pszFilePath);
                        }
                        pItem->Release();
                    }
                }
                pItems->Release();
            }
        }
        pFileOpen->Release();
    }

    CoUninitialize();
    return result;
}
#else
// Linux/Mac 回退
static std::vector<std::string> openFileDialog(const char*, bool = true) {
    return {};
}
#endif

// =====================================================================
// App 实现
// =====================================================================

App::App() = default;

App::~App() {
    // 保存校准参数
    std::string calibPath = "training_data/calibration.json";
    Training::CalibrationResult r;
    r.bestConfThreshold = m_confThreshold;
    r.bestIouThreshold = m_iouThreshold;
    r.bestMorphOpen = m_morphOpen;
    r.bestMorphClose = m_morphClose;
    r.bestMorphIterations = m_morphIterations;
    Training::Calibrator::saveToJson(r, calibPath);
}

bool App::initialize(const std::string& modelPath) {
    m_modelPath = modelPath;

    // 确定运行目录
    m_baseDir = std::filesystem::current_path().string();

    // 创建 GUI
    m_window = std::make_unique<MainWindow>();
    if (!m_window->initialize(u8"人物自动勾选系统", 1280, 800)) {
        return false;
    }

    // 设置回调
    m_window->setImportCallback([this]() { return onImportImage(); });
    m_window->setDetectCallback([this]() { onDetect(); });
    m_window->setExportCallback([this]() { onExport(); });
    m_window->setCalibrateCallback([this]() { onCalibrate(); });
    m_window->setFeedbackCallback([this]() { onFeedback(); });

    // 先显示窗口（避免模型加载期间白屏）
    m_window->showSplash(u8"正在加载 AI 模型，请稍候...");

    // 拦截 OpenCV 错误（防止 ONNX 解析失败直接崩程序）
    cv::redirectError([](int, const char*, const char* err_msg, const char*, int, void*) {
        std::cerr << "[OpenCV Error] " << (err_msg ? err_msg : "unknown") << std::endl;
        return 0;  // 返回 0 阻止 OpenCV 调用 terminate
    });

    // 加载 YOLO 模型
    m_yoloEngine = std::make_unique<YoloDetector::Engine>();
    std::string errorMsg;
    if (!m_yoloEngine->loadModel(modelPath, errorMsg)) {
        m_window->addLogError(u8"模型加载失败: " + errorMsg);
        m_window->showErrorDialog(u8"模型加载错误", errorMsg +
            u8"\n\n请确保 models/ 目录下有 ONNX 模型文件。\n"
            u8"建议下载 YOLOv8n-seg ONNX 模型。");
        // 不阻止程序启动，允许在无模型时浏览界面
    } else {
        auto info = m_yoloEngine->getModelInfo();
        m_window->addLogSuccess(u8"YOLO 模型加载成功！");
        m_window->addLogInfo(
            u8"模型输入: " + std::to_string(info.inputSize.width) + "x" +
            std::to_string(info.inputSize.height) +
            (info.hasMask ? u8"  |  支持分割 mask" : u8"  |  仅检测"));
        m_window->addLogInfo(
            u8"类别数: " + std::to_string(info.numClasses));
    }

    // 初始化训练组件
    m_dataManager = std::make_unique<Training::DataManager>(
        "training_data/original", "training_data/masks");
    m_calibrator = std::make_unique<Training::Calibrator>();

    // 设置校准器的推理函数
    m_calibrator->setInferFunction(
        [this](const cv::Mat& img, float conf, float iou) -> cv::Mat {
            if (!m_yoloEngine || !m_yoloEngine->isLoaded()) return cv::Mat();
            auto detections = m_yoloEngine->detect(img, conf, iou);
            return m_yoloEngine->generateMask(img.size(), detections);
        });

    m_calibrator->setPostProcessFunction(
        [](const cv::Mat& rawMask, int mo, int mc, int mi) -> cv::Mat {
            Segmentor::Parameters params;
            params.threshold = 0.5f;
            params.morphOpenKernel = mo;
            params.morphCloseKernel = mc;
            params.morphIterations = mi;
            return Segmentor::process(rawMask, params);
        });

    // 加载已保存的校准参数
    std::string calibPath = "training_data/calibration.json";
    if (std::filesystem::exists(calibPath)) {
        auto cr = Training::Calibrator::loadFromJson(calibPath);
        m_confThreshold = cr.bestConfThreshold;
        m_iouThreshold = cr.bestIouThreshold;
        m_morphOpen = cr.bestMorphOpen;
        m_morphClose = cr.bestMorphClose;
        m_morphIterations = cr.bestMorphIterations;
        m_window->addLogInfo(u8"已加载校准参数 (IoU: " +
                             std::to_string(cr.bestAvgIoU).substr(0, 5) + ")");
    }

    // 初始化反馈对话框状态
    m_feedbackState = FeedbackDialog::State{};
    m_feedbackState.onSave = [this](const FeedbackDialog::FeedbackRecord& record) {
        onFeedbackSave(record);
    };

    // 确保导出目录存在
    ExportManager::ensureOutputDir(m_baseDir);

    return true;
}

void App::run() {
    m_window->run();
}

// =====================================================================
// 回调实现
// =====================================================================

std::vector<std::string> App::onImportImage() {
    auto files = openFileDialog("图片文件 (*.jpg;*.jpeg;*.png;*.bmp)\0*.jpg;*.jpeg;*.png;*.bmp\0");

    if (files.empty()) return files;

    if (m_window->getMode() == AppMode::Training) {
        // 训练模式：导入图片到素材库
        // 简单处理：第一个选中的作为原图
        // 需要用户事先将文件放入素材库目录
        int count = m_dataManager->scan();
        m_window->addLogInfo(u8"素材库扫描完成，找到 " +
                             std::to_string(count) + u8" 组参考图片");
    } else {
        // 使用模式：加载选中的第一张图片
        std::string errorMsg;
        cv::Mat image = ImageUtils::loadImage(files[0], errorMsg);
        if (image.empty()) {
            m_window->addLogError(errorMsg);
            m_window->showErrorDialog(u8"导入失败", errorMsg);
            return files;
        }

        m_currentImagePath = files[0];
        m_currentImage = image;
        m_outlinedResult.release();
        m_bgRemovedResult.release();
        m_currentMask.release();

        m_window->setOriginalImage(image);
        m_window->setOutlinedImage(cv::Mat());
        m_window->setBackgroundRemovedImage(cv::Mat());
        m_window->setPersonCount(0);
        m_window->setProcessingProgress(-1.0f);

        m_window->addLogSuccess(u8"图片加载成功: " +
                                ImageUtils::getBasename(files[0]) +
                                u8" (" + std::to_string(image.cols) + "x" +
                                std::to_string(image.rows) + ")");
    }

    return files;
}

void App::onDetect() {
    if (m_currentImage.empty()) {
        m_window->showErrorDialog(u8"检测失败", u8"请先导入图片。");
        return;
    }

    if (!m_yoloEngine || !m_yoloEngine->isLoaded()) {
        m_window->showErrorDialog(u8"检测失败", u8"模型未加载，无法检测。");
        return;
    }

    m_window->addLogInfo(u8"开始检测人物...");
    m_window->setProcessingProgress(0.0f);

    // 从 GUI 读取当前参数
    float conf = m_window->getSensitivity();
    float iou = m_iouThreshold;

    // 运行检测
    auto detections = m_yoloEngine->detect(m_currentImage, conf, iou);
    int personCount = static_cast<int>(detections.size());

    m_window->setProcessingProgress(0.5f);

    if (personCount == 0) {
        m_window->addLogError(u8"未检测到人物。请尝试降低灵敏度后重试。");
        m_window->setPersonCount(0);
        m_window->setProcessingProgress(-1.0f);
        return;
    }

    m_window->addLogSuccess(u8"检测到 " + std::to_string(personCount) + u8" 个人物");

    // 生成 mask
    cv::Mat rawMask;
    if (m_yoloEngine->getModelInfo().hasMask) {
        rawMask = m_yoloEngine->generateMask(m_currentImage.size(), detections);
    } else {
        // 无分割模型：用 bbox 填充粗略 mask
        rawMask = cv::Mat::zeros(m_currentImage.size(), CV_8UC1);
        for (const auto& det : detections) {
            cv::Rect r(static_cast<int>(det.bbox.x), static_cast<int>(det.bbox.y),
                       static_cast<int>(det.bbox.width), static_cast<int>(det.bbox.height));
            // 确保矩形在图像范围内
            r &= cv::Rect(0, 0, m_currentImage.cols, m_currentImage.rows);
            cv::rectangle(rawMask, r, cv::Scalar(255), cv::FILLED);
        }
    }

    // 后处理 mask
    Segmentor::Parameters segParams;
    segParams.threshold = 0.5f;
    segParams.morphOpenKernel = m_morphOpen;
    segParams.morphCloseKernel = m_morphClose;
    segParams.morphIterations = m_morphIterations;

    cv::Mat refinedMask = Segmentor::process(rawMask, segParams);
    m_currentMask = refinedMask;

    m_window->setProcessingProgress(0.7f);

    // 生成轮廓叠加图
    if (m_window->isOutliningEnabled()) {
        cv::Mat outlined = m_currentImage.clone();

        // 先添加半透明遮罩
        cv::Mat withOverlay = ImageUtils::createMaskOverlay(
            outlined, refinedMask, 0.25, cv::Scalar(0, 255, 0));

        // 提取并绘制轮廓
        Outliner::Parameters outlineParams;
        outlineParams.color = cv::Scalar(0, 255, 0);
        outlineParams.thickness = m_window->getOutlineThickness();
        auto contourResult = Outliner::extractContours(refinedMask, outlineParams);
        Outliner::drawContours(withOverlay, contourResult.contours,
                               outlineParams.color, outlineParams.thickness);

        m_outlinedResult = withOverlay;
        m_window->setOutlinedImage(m_outlinedResult);
    }

    // 生成背景去除图
    if (m_window->isBackgroundRemovalEnabled()) {
        BackgroundRemover::Parameters bgParams;
        bgParams.bgColor = cv::Scalar(255, 255, 255);
        bgParams.featherPixels = 1;
        m_bgRemovedResult = BackgroundRemover::remove(m_currentImage, refinedMask, bgParams);
        m_window->setBackgroundRemovedImage(m_bgRemovedResult);
    }

    m_window->setPersonCount(personCount);
    m_window->setProcessingProgress(-1.0f);
    m_window->setMask(refinedMask);
    m_window->addLogSuccess(u8"检测完成！");
}

void App::onExport() {
    if (m_outlinedResult.empty() && m_bgRemovedResult.empty()) {
        m_window->showErrorDialog(u8"导出失败", u8"没有可导出的结果。请先执行检测。");
        return;
    }

    ExportManager::ExportItem item;
    item.originalFilename = m_currentImagePath;
    item.outlinedImage = m_outlinedResult;
    item.backgroundRemovedImage = m_bgRemovedResult;
    item.mask = m_currentMask;

    std::string savedPath = ExportManager::exportSingleResult(item, m_baseDir);
    if (!savedPath.empty()) {
        m_window->addLogSuccess(u8"导出成功！保存在: 勾选人物导出/");
        m_window->showInfoDialog(u8"导出成功",
            u8"结果已保存到:\n勾选人物导出/\n\n"
            u8"包含以下文件:\n"
            u8"  • 轮廓勾选图 (_outlined_)\n"
            u8"  • 背景去除图 (_cutout_)\n"
            u8"  • 分割遮罩 (_mask_)");
    } else {
        m_window->addLogError(u8"导出失败");
        m_window->showErrorDialog(u8"导出失败", u8"无法保存图片文件。");
    }
}

void App::onCalibrate() {
    if (!m_yoloEngine || !m_yoloEngine->isLoaded()) {
        m_window->showErrorDialog(u8"校准失败", u8"模型未加载。");
        return;
    }

    m_window->addLogInfo(u8"扫描素材库...");
    int count = m_dataManager->scan();

    if (count == 0) {
        m_window->showErrorDialog(u8"素材库为空",
            u8"未找到参考图片对。\n\n"
            u8"请将原始照片放入 training_data/original/\n"
            u8"将对应的精确人物切图放入 training_data/masks/\n\n"
            u8"文件名需要匹配（如 photo_001.jpg 和 photo_001_mask.png）");
        m_window->addLogError(u8"素材库为空，无法校准");
        return;
    }

    m_window->addLogInfo(u8"找到 " + std::to_string(count) + u8" 组参考图片，开始加载...");

    // 限制同时加载的数量
    int maxLoad = std::min(count, 20);
    int loaded = m_dataManager->loadAll(maxLoad);
    m_window->addLogInfo(u8"已加载 " + std::to_string(loaded) + u8" 组图片");

    // 收集图片对
    std::vector<cv::Mat> originals, masks;
    const auto& pairs = m_dataManager->getPairs();
    for (int i = 0; i < loaded; ++i) {
        if (pairs[i].loaded) {
            originals.push_back(pairs[i].originalImage);
            masks.push_back(pairs[i].maskImage);
        }
    }

    if (originals.empty()) {
        m_window->showErrorDialog(u8"校准失败", u8"无法加载参考图片。");
        return;
    }

    m_window->addLogInfo(u8"开始参数校准（网格搜索），可能需要几分钟...");
    m_window->setProcessingProgress(0.0f);

    // 在后台运行校准
    // 注意：这里简化了，实际应放在单独线程
    auto result = m_calibrator->calibrate(
        originals, masks,
        [this](int current, int total) {
            float progress = static_cast<float>(current) / total;
            m_window->setProcessingProgress(progress);
        });

    // 应用最优参数
    m_confThreshold = result.bestConfThreshold;
    m_iouThreshold = result.bestIouThreshold;
    m_morphOpen = result.bestMorphOpen;
    m_morphClose = result.bestMorphClose;
    m_morphIterations = result.bestMorphIterations;

    m_window->setProcessingProgress(-1.0f);

    // 保存校准结果
    Training::Calibrator::saveToJson(result, "training_data/calibration.json");

    // 报告结果
    char resultMsg[512];
    std::snprintf(resultMsg, sizeof(resultMsg),
        u8"校准完成！最优参数:\n\n"
        u8"置信度阈值: %.2f\n"
        u8"IoU 阈值: %.2f\n"
        u8"形态学开运算: %d\n"
        u8"形态学闭运算: %d\n"
        u8"形态学迭代: %d\n"
        u8"平均 IoU: %.4f\n\n"
        u8"参数已保存到 training_data/calibration.json",
        result.bestConfThreshold, result.bestIouThreshold,
        result.bestMorphOpen, result.bestMorphClose, result.bestMorphIterations,
        result.bestAvgIoU);

    m_window->addLogSuccess(u8"校准完成！最优平均 IoU: " +
                            std::to_string(result.bestAvgIoU).substr(0, 6));
    m_window->showInfoDialog(u8"校准完成", resultMsg);
}

void App::onFeedback() {
    if (m_currentImage.empty() || m_currentMask.empty()) {
        m_window->showErrorDialog(u8"无法反馈",
            u8"请先导入图片并执行检测，然后才能进行反馈。");
        return;
    }

    m_window->addLogInfo(u8"打开意见反馈窗口...");
    FeedbackDialog::open(m_feedbackState, m_currentImage,
                         m_currentMask, m_currentImagePath);
}

void App::onFeedbackSave(const FeedbackDialog::FeedbackRecord& record) {
    // 保存反馈记录到文件
    std::string feedbackDir = "feedback_data";
    if (!std::filesystem::exists(feedbackDir)) {
        std::filesystem::create_directories(feedbackDir);
    }

    // 保存修正后的 mask
    std::string maskPath = feedbackDir + "/corrected_mask_" + record.timestamp + ".png";
    cv::imwrite(maskPath, record.correctedMask);

    // 保存原图（如果还没在素材库的话）
    std::string origPath = feedbackDir + "/original_" + record.timestamp + ".jpg";
    cv::imwrite(origPath, m_currentImage);

    // 同时复制到素材库供后续校准使用
    std::string trainOrigPath = "training_data/original/" +
        ImageUtils::getBasename(m_currentImagePath) + ".jpg";
    std::string trainMaskPath = "training_data/masks/" +
        ImageUtils::getBasename(m_currentImagePath) + "_corrected.png";

    cv::imwrite(trainOrigPath, m_currentImage);
    cv::imwrite(trainMaskPath, record.correctedMask);

    m_window->addLogSuccess(u8"反馈已保存！修正后的数据已加入素材库。");
    m_window->addLogInfo(u8"备注: " + record.notes);

    m_window->showInfoDialog(u8"反馈已保存",
        u8"您的修正已保存到素材库。\n\n"
        u8"下次运行校准时将使用这些数据改进参数。\n\n"
        u8"感谢您的反馈！");
}

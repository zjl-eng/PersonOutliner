#include "App.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

static std::string findModelPath() {
    // 搜索顺序：models/ 目录 → 当前目录 → 上级目录
    std::vector<std::string> searchDirs = {
        "models",
        ".",
        "..",
        "../models",
    };

    std::vector<std::string> modelNames = {
        "yolov8n-seg.onnx",
        "yolov8s-seg.onnx",
        "yolov8m-seg.onnx",
        "yolov8n.onnx",
        "yolov11n-seg.onnx",
        "yolov11s-seg.onnx",
    };

    for (const auto& dir : searchDirs) {
        for (const auto& name : modelNames) {
            std::string path = dir + "/" + name;
            if (std::filesystem::exists(path)) {
                return path;
            }
        }
    }

    // 没找到，返回默认路径（程序会提示用户）
    return "models/yolov8n-seg.onnx";
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Windows: 设置控制台输出为 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << u8"========================================" << std::endl;
    std::cout << u8"  人物自动勾选系统 v1.0" << std::endl;
    std::cout << u8"  YOLO + OpenCV DNN + Dear ImGui" << std::endl;
    std::cout << u8"========================================" << std::endl;

    // 查找模型文件
    std::string modelPath = findModelPath();

    if (argc > 1) {
        modelPath = argv[1];  // 命令行参数优先
    }

    std::cout << u8"模型路径: " << modelPath << std::endl;

    // 确保必要目录存在
    std::vector<std::string> dirs = {
        "models",
        "training_data/original",
        "training_data/masks",
        "resources/fonts",
        "feedback_data",
    };
    for (const auto& dir : dirs) {
        if (!std::filesystem::exists(dir)) {
            std::filesystem::create_directories(dir);
        }
    }

    // 启动应用
    App app;
    if (!app.initialize(modelPath)) {
        std::cerr << u8"初始化失败，程序退出。" << std::endl;
        return 1;
    }

    app.run();

    std::cout << u8"程序正常退出。" << std::endl;
    return 0;
}

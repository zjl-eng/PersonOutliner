#include "ExportManager.h"

#include <opencv2/imgcodecs.hpp>

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>

namespace ExportManager {

namespace {

std::string generateTimestamp() {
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

std::string getBaseName(const std::string& path) {
    return std::filesystem::path(path).stem().string();
}

} // anonymous namespace

std::string getOutputDir(const std::string& baseDir) {
    std::filesystem::path dir(baseDir);
    dir /= u8"勾选人物导出";
    return dir.string();
}

bool ensureOutputDir(const std::string& baseDir) {
    std::string dir = getOutputDir(baseDir);
    if (!std::filesystem::exists(dir)) {
        return std::filesystem::create_directories(dir);
    }
    return true;
}

std::string exportSingleResult(const ExportItem& item,
                                const std::string& outputBaseDir) {
    if (item.outlinedImage.empty() && item.backgroundRemovedImage.empty()) {
        return "";
    }

    std::string outDir = getOutputDir(outputBaseDir);
    if (!std::filesystem::exists(outDir)) {
        std::filesystem::create_directories(outDir);
    }

    std::string baseName = getBaseName(item.originalFilename);
    std::string timestamp = generateTimestamp();
    std::vector<std::string> savedFiles;

    // 导出轮廓叠加图
    if (!item.outlinedImage.empty()) {
        std::string filename = baseName + "_outlined_" + timestamp + ".jpg";
        std::string fullPath = (std::filesystem::path(outDir) / filename).string();
        std::vector<int> params = { cv::IMWRITE_JPEG_QUALITY, 95 };
        if (cv::imwrite(fullPath, item.outlinedImage, params)) {
            savedFiles.push_back(fullPath);
        }
    }

    // 导出背景去除图
    if (!item.backgroundRemovedImage.empty()) {
        std::string filename = baseName + "_cutout_" + timestamp + ".jpg";
        std::string fullPath = (std::filesystem::path(outDir) / filename).string();
        std::vector<int> params = { cv::IMWRITE_JPEG_QUALITY, 95 };
        if (cv::imwrite(fullPath, item.backgroundRemovedImage, params)) {
            savedFiles.push_back(fullPath);
        }
    }

    // 导出 mask（PNG 无损）
    if (!item.mask.empty()) {
        std::string filename = baseName + "_mask_" + timestamp + ".png";
        std::string fullPath = (std::filesystem::path(outDir) / filename).string();
        std::vector<int> params = { cv::IMWRITE_PNG_COMPRESSION, 3 };
        if (cv::imwrite(fullPath, item.mask, params)) {
            savedFiles.push_back(fullPath);
        }
    }

    return savedFiles.empty() ? "" : savedFiles[0];
}

std::vector<std::string> exportResults(
    const std::vector<ExportItem>& items,
    const std::string& outputBaseDir,
    std::function<void(int, int)> progressCallback) {

    std::vector<std::string> exportedFiles;
    ensureOutputDir(outputBaseDir);

    int total = static_cast<int>(items.size());
    for (int i = 0; i < total; ++i) {
        std::string saved = exportSingleResult(items[i], outputBaseDir);
        if (!saved.empty()) {
            exportedFiles.push_back(saved);
        }
        if (progressCallback) {
            progressCallback(i + 1, total);
        }
    }

    return exportedFiles;
}

} // namespace ExportManager

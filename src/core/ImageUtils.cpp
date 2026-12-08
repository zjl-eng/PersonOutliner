#include "ImageUtils.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <sstream>

namespace ImageUtils {

cv::Mat loadImage(const std::string& path, std::string& errorMsg) {
    if (!std::filesystem::exists(path)) {
        errorMsg = "文件不存在: " + path;
        return cv::Mat();
    }

    cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);
    if (image.empty()) {
        errorMsg = "无法加载图片，请确认文件格式正确 (支持 JPG/PNG/BMP): " + path;
        return cv::Mat();
    }

    return image;
}

bool saveImage(const std::string& path, const cv::Mat& image,
               int jpgQuality, std::string& errorMsg) {
    if (image.empty()) {
        errorMsg = "图片为空，无法保存";
        return false;
    }

    // 确保输出目录存在
    std::filesystem::path filePath(path);
    auto parentDir = filePath.parent_path();
    if (!parentDir.empty() && !std::filesystem::exists(parentDir)) {
        std::filesystem::create_directories(parentDir);
    }

    std::vector<int> params;
    std::string ext = getExtension(path);
    if (ext == ".jpg" || ext == ".jpeg") {
        params = { cv::IMWRITE_JPEG_QUALITY, jpgQuality };
    } else if (ext == ".png") {
        params = { cv::IMWRITE_PNG_COMPRESSION, 3 };
    }

    bool ok = cv::imwrite(path, image, params);
    if (!ok) {
        errorMsg = "图片保存失败: " + path;
    }
    return ok;
}

void drawContoursOnImage(cv::Mat& image,
                         const std::vector<std::vector<cv::Point>>& contours,
                         const cv::Scalar& color, int thickness) {
    cv::drawContours(image, contours, -1, color, thickness, cv::LINE_AA);
}

cv::Mat createMaskOverlay(const cv::Mat& original, const cv::Mat& mask,
                          double alpha, const cv::Scalar& color) {
    cv::Mat overlay = original.clone();
    cv::Mat coloredMask(original.size(), original.type(), color);
    coloredMask.copyTo(overlay, mask);
    cv::Mat result;
    cv::addWeighted(original, 1.0 - alpha, overlay, alpha, 0.0, result);
    return result;
}

cv::Mat removeBackground(const cv::Mat& original, const cv::Mat& mask,
                          const cv::Scalar& bgColor) {
    cv::Mat result = cv::Mat(original.size(), original.type(), bgColor);
    original.copyTo(result, mask);
    return result;
}

cv::Mat createComparisonImage(const cv::Mat& original, const cv::Mat& result,
                               int spacing) {
    int totalWidth = original.cols + result.cols + spacing;
    int totalHeight = std::max(original.rows, result.rows);

    cv::Mat comparison(totalHeight, totalWidth, CV_8UC3, cv::Scalar(50, 50, 50));

    cv::Mat leftROI = comparison(cv::Rect(0, 0, original.cols, original.rows));
    original.copyTo(leftROI);

    cv::Mat rightROI = comparison(
        cv::Rect(original.cols + spacing, 0, result.cols, result.rows));
    result.copyTo(rightROI);

    // 添加标签
    cv::putText(comparison, "Original", cv::Point(10, 30),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
    cv::putText(comparison, "Result", cv::Point(original.cols + spacing + 10, 30),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);

    return comparison;
}

std::string getBasename(const std::string& path) {
    return std::filesystem::path(path).stem().string();
}

std::string getExtension(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext;
}

bool isSupportedFormat(const std::string& path) {
    std::string ext = getExtension(path);
    for (const auto& supported : SUPPORTED_EXTENSIONS) {
        if (ext == supported) return true;
    }
    return false;
}

std::string getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

cv::Mat resizeToFit(const cv::Mat& image, int maxWidth, int maxHeight) {
    if (image.cols <= maxWidth && image.rows <= maxHeight) {
        return image.clone();
    }
    double scaleW = static_cast<double>(maxWidth) / image.cols;
    double scaleH = static_cast<double>(maxHeight) / image.rows;
    double scale = std::min(scaleW, scaleH);
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    return resized;
}

} // namespace ImageUtils

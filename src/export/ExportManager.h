#pragma once

#include <opencv2/core.hpp>

#include <functional>
#include <string>
#include <vector>

namespace ExportManager {

// 导出项
struct ExportItem {
    cv::Mat outlinedImage;       // 轮廓叠加图
    cv::Mat backgroundRemovedImage; // 背景去除图
    cv::Mat mask;                 // 分割 mask
    std::string originalFilename; // 原始文件名
};

// 导出一组结果到"勾选人物导出"文件夹
// @param items            导出项列表
// @param outputBaseDir    输出基础目录（将在其下创建"勾选人物导出"子目录）
// @param progressCallback 进度回调 (current, total)
// @return 成功导出的文件路径列表
std::vector<std::string> exportResults(
    const std::vector<ExportItem>& items,
    const std::string& outputBaseDir = ".",
    std::function<void(int, int)> progressCallback = nullptr);

// 导出单个结果
// @return 成功导出的文件路径（失败时为空）
std::string exportSingleResult(
    const ExportItem& item,
    const std::string& outputBaseDir = ".");

// 获取输出目录路径
std::string getOutputDir(const std::string& baseDir = ".");

// 确保输出目录存在
bool ensureOutputDir(const std::string& baseDir = ".");

} // namespace ExportManager

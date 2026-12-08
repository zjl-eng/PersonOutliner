#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <vector>

namespace ImageUtils {

// 支持的图片格式
const std::vector<std::string> SUPPORTED_EXTENSIONS = { ".jpg", ".jpeg", ".png", ".bmp" };

// 加载图片，返回是否成功。errorMsg 为中文错误信息。
cv::Mat loadImage(const std::string& path, std::string& errorMsg);

// 保存图片为 JPG（质量 0-100，默认 95）
bool saveImage(const std::string& path, const cv::Mat& image,
               int jpgQuality, std::string& errorMsg);

// 在原图上绘制轮廓线
// @param image   原始图像（会被直接修改）
// @param contours 轮廓点集
// @param color   轮廓颜色（默认绿色）
// @param thickness 线宽
void drawContoursOnImage(cv::Mat& image,
                         const std::vector<std::vector<cv::Point>>& contours,
                         const cv::Scalar& color = cv::Scalar(0, 255, 0),
                         int thickness = 3);

// 创建半透明遮罩叠加图
// @param original  原始图像
// @param mask      二值 mask（0=背景, 255=人物）
// @param alpha     遮罩透明度 [0, 1]
// @param color     遮罩颜色
cv::Mat createMaskOverlay(const cv::Mat& original, const cv::Mat& mask,
                          double alpha = 0.3,
                          const cv::Scalar& color = cv::Scalar(0, 255, 0));

// 创建背景去除图（人物保留，背景替换为白色）
// @param original    原始图像
// @param mask        二值 mask
// @param bgColor     背景替换颜色（默认白色）
cv::Mat removeBackground(const cv::Mat& original, const cv::Mat& mask,
                          const cv::Scalar& bgColor = cv::Scalar(255, 255, 255));

// 创建左右对比图（原图 | 结果）
cv::Mat createComparisonImage(const cv::Mat& original, const cv::Mat& result,
                               int spacing = 10);

// 获取文件基本名（不含扩展名）
std::string getBasename(const std::string& path);

// 获取文件扩展名（小写）
std::string getExtension(const std::string& path);

// 检查是否为支持的图片格式
bool isSupportedFormat(const std::string& path);

// 生成时间戳字符串 (yyyyMMdd_HHmmss)
std::string getTimestamp();

// 缩放图像以适应显示区域，保持宽高比
cv::Mat resizeToFit(const cv::Mat& image, int maxWidth, int maxHeight);

} // namespace ImageUtils

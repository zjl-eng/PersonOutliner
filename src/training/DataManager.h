#pragma once

#include <opencv2/core.hpp>

#include <string>
#include <vector>

namespace Training {

// 一组参考数据：原图 + ground truth mask
struct ReferencePair {
    std::string name;         // 文件基本名（用于匹配）
    std::string originalPath; // 原始照片路径
    std::string maskPath;     // 对应 mask 路径
    cv::Mat originalImage;    // 原始照片（加载后缓存）
    cv::Mat maskImage;        // mask 图像（加载后缓存）
    bool loaded = false;
};

class DataManager {
public:
    DataManager();
    explicit DataManager(const std::string& originalDir,
                         const std::string& maskDir);

    // 设置素材库目录
    void setDirectories(const std::string& originalDir,
                        const std::string& maskDir);

    // 扫描目录，自动匹配原图和 mask
    // 匹配规则：相同文件基本名的原图和 mask（如 photo_001.jpg ↔ photo_001_mask.png）
    // @return 成功匹配的配对数量
    int scan();

    // 获取所有配对
    const std::vector<ReferencePair>& getPairs() const;

    // 加载所有配对的图像到内存
    // @param maxPairs 最大加载数量（0 = 全部）
    int loadAll(int maxPairs = 0);

    // 添加一组配对
    void addPair(const std::string& originalPath, const std::string& maskPath);

    // 移除配对
    void removePair(int index);

    // 获取配对数量
    int getCount() const;

    // 清空所有配对
    void clear();

private:
    std::string m_originalDir;
    std::string m_maskDir;
    std::vector<ReferencePair> m_pairs;
};

} // namespace Training

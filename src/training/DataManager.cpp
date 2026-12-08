#include "DataManager.h"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <filesystem>

namespace Training {

DataManager::DataManager() = default;

DataManager::DataManager(const std::string& originalDir,
                         const std::string& maskDir)
    : m_originalDir(originalDir), m_maskDir(maskDir) {
}

void DataManager::setDirectories(const std::string& originalDir,
                                  const std::string& maskDir) {
    m_originalDir = originalDir;
    m_maskDir = maskDir;
}

int DataManager::scan() {
    m_pairs.clear();

    if (!std::filesystem::exists(m_originalDir) ||
        !std::filesystem::exists(m_maskDir)) {
        return 0;
    }

    // 收集所有原始图片
    std::vector<std::filesystem::path> originalFiles;
    for (const auto& entry : std::filesystem::directory_iterator(m_originalDir)) {
        if (entry.is_regular_file()) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp") {
                originalFiles.push_back(entry.path());
            }
        }
    }

    // 收集所有 mask 文件
    std::vector<std::filesystem::path> maskFiles;
    for (const auto& entry : std::filesystem::directory_iterator(m_maskDir)) {
        if (entry.is_regular_file()) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp") {
                maskFiles.push_back(entry.path());
            }
        }
    }

    // 匹配：寻找同名的原图和 mask
    for (const auto& origPath : originalFiles) {
        std::string origStem = origPath.stem().string();

        for (const auto& maskPath : maskFiles) {
            std::string maskStem = maskPath.stem().string();

            // 匹配规则：
            // 1. 完全同名
            // 2. maskStem 以 origStem 开头（如 photo_001_mask ↔ photo_001）
            // 3. maskStem 包含 origStem
            bool match = (maskStem == origStem) ||
                         (maskStem.find(origStem) == 0) ||
                         (origStem.find(maskStem) == 0);

            if (match) {
                ReferencePair pair;
                pair.name = origStem;
                pair.originalPath = origPath.string();
                pair.maskPath = maskPath.string();
                m_pairs.push_back(std::move(pair));
                break; // 每个原图只匹配一个 mask
            }
        }
    }

    return static_cast<int>(m_pairs.size());
}

const std::vector<ReferencePair>& DataManager::getPairs() const {
    return m_pairs;
}

int DataManager::loadAll(int maxPairs) {
    int loaded = 0;
    int limit = (maxPairs > 0) ? std::min(maxPairs, static_cast<int>(m_pairs.size()))
                               : static_cast<int>(m_pairs.size());

    for (int i = 0; i < limit; ++i) {
        auto& pair = m_pairs[i];
        if (pair.loaded) continue;

        pair.originalImage = cv::imread(pair.originalPath, cv::IMREAD_COLOR);
        pair.maskImage = cv::imread(pair.maskPath, cv::IMREAD_GRAYSCALE);

        if (!pair.originalImage.empty() && !pair.maskImage.empty()) {
            // 确保 mask 尺寸与原图一致
            if (pair.maskImage.size() != pair.originalImage.size()) {
                cv::resize(pair.maskImage, pair.maskImage,
                           pair.originalImage.size(), 0, 0, cv::INTER_NEAREST);
            }
            // 确保 mask 是二值图
            cv::threshold(pair.maskImage, pair.maskImage, 127, 255, cv::THRESH_BINARY);
            pair.loaded = true;
            ++loaded;
        }
    }

    return loaded;
}

void DataManager::addPair(const std::string& originalPath,
                           const std::string& maskPath) {
    ReferencePair pair;
    pair.name = std::filesystem::path(originalPath).stem().string();
    pair.originalPath = originalPath;
    pair.maskPath = maskPath;
    m_pairs.push_back(std::move(pair));
}

void DataManager::removePair(int index) {
    if (index >= 0 && index < static_cast<int>(m_pairs.size())) {
        m_pairs.erase(m_pairs.begin() + index);
    }
}

int DataManager::getCount() const {
    return static_cast<int>(m_pairs.size());
}

void DataManager::clear() {
    m_pairs.clear();
}

} // namespace Training

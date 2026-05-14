#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

struct MediaIndex
{
    std::vector<std::string> audio;
    std::vector<std::string> video;
    std::vector<std::string> images;
};

class MediaScanner
{
public:
    MediaScanner(const std::filesystem::path& root, int intervalSeconds);

    void run();

    static std::filesystem::path getHomePath();

private:
    std::filesystem::path rootDir_;
    std::filesystem::path reportPath_;
    int intervalSeconds_;

    MediaIndex collectFiles() const;
    void saveReport(const MediaIndex& files) const;

    void writeJsonArray(std::ofstream& file,
                    const std::string& name,
                    const std::vector<std::string>& values,
                    bool addTrailingComma) const;

    bool isAudioFile(const std::filesystem::path& filePath) const;
    bool isVideoFile(const std::filesystem::path& filePath) const;
    bool isImageFile(const std::filesystem::path& filePath) const;

    static std::string getLowerExtension(const std::filesystem::path& filePath);
    static std::string escapeJson(const std::string& text);
};

#include "MediaScanner.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

namespace fs = std::filesystem;

namespace
{
const std::set<std::string> kAudioExtensions = {
    ".aac", ".flac", ".mp3", ".ogg", ".wav"
};

const std::set<std::string> kVideoExtensions = {
    ".avi", ".mkv", ".mov", ".mp4", ".mpeg", ".mpg"
};

const std::set<std::string> kImageExtensions = {
    ".bmp", ".gif", ".jpeg", ".jpg", ".png", ".webp"
};

void sortMediaIndex(MediaIndex& files)
{
    std::sort(files.audio.begin(), files.audio.end());
    std::sort(files.video.begin(), files.video.end());
    std::sort(files.images.begin(), files.images.end());
}
}

MediaScanner::MediaScanner(const fs::path& root, int intervalSeconds)
    : rootDir_(root),
      reportPath_(getHomePath() / ".media_files"),
      intervalSeconds_(intervalSeconds)
{
    if (!fs::exists(rootDir_)) {
        throw std::runtime_error("scan path does not exist");
    }

    if (!fs::is_directory(rootDir_)) {
        throw std::runtime_error("scan path is not a directory");
    }

    if (intervalSeconds_ <= 0) {
        throw std::runtime_error("interval must be greater than zero");
    }
}

void MediaScanner::run()
{
    std::cout << "Watching: " << rootDir_ << '\n';
    std::cout << "Writing report to: " << reportPath_ << '\n';
    std::cout << "Rescan interval: " << intervalSeconds_ << " sec" << '\n';

    while (true) {
        MediaIndex files = collectFiles();
        saveReport(files);

        std::cout << "Report updated."
                  << " audio=" << files.audio.size()
                  << " video=" << files.video.size()
                  << " images=" << files.images.size()
                  << '\n';

        std::this_thread::sleep_for(std::chrono::seconds(intervalSeconds_));
    }
}

fs::path MediaScanner::getHomePath()
{
    if (const char* home = std::getenv("HOME")) {
        return fs::path(home);
    }

    if (const char* userProfile = std::getenv("USERPROFILE")) {
        return fs::path(userProfile);
    }

    throw std::runtime_error("home directory was not found");
}

MediaIndex MediaScanner::collectFiles() const
{
    MediaIndex files;

    std::error_code error;
    fs::recursive_directory_iterator it(
        rootDir_,
        fs::directory_options::skip_permission_denied,
        error);

    if (error) {
        throw std::runtime_error("failed to start directory scan: " + error.message());
    }

    for (const auto& entry : it) {
        std::error_code statusError;
        if (!entry.is_regular_file(statusError)) {
            continue;
        }

        const fs::path& filePath = entry.path();
        const std::string fileName = filePath.filename().string();

        if (isAudioFile(filePath)) {
            files.audio.push_back(fileName);
            continue;
        }

        if (isVideoFile(filePath)) {
            files.video.push_back(fileName);
            continue;
        }

        if (isImageFile(filePath)) {
            files.images.push_back(fileName);
        }
    }

    sortMediaIndex(files);
    return files;
}

void MediaScanner::saveReport(const MediaIndex& files) const
{
    std::ofstream out(reportPath_);

    if (!out) {
        throw std::runtime_error("cannot open output file: " + reportPath_.string());
    }

    out << "{\n";
    writeJsonArray(out, "audio", files.audio, true);
    writeJsonArray(out, "video", files.video, true);
    writeJsonArray(out, "images", files.images, false);
    out << "}\n";
}

void MediaScanner::writeJsonArray(std::ofstream& file,
                                  const std::string& name,
                                  const std::vector<std::string>& values,
                                  bool addTrailingComma) const
{
    file << "  \"" << name << "\": [";

    if (!values.empty()) {
        file << '\n';
    }

    for (std::size_t i = 0; i < values.size(); ++i) {
        file << "    \"" << escapeJson(values[i]) << "\"";

        if (i + 1 != values.size()) {
            file << ",";
        }

        file << '\n';
    }

    file << "  ]";

    if (addTrailingComma) {
        file << ",";
    }

    file << '\n';
}

bool MediaScanner::isAudioFile(const fs::path& filePath) const
{
    return kAudioExtensions.find(getLowerExtension(filePath)) != kAudioExtensions.end();
}

bool MediaScanner::isVideoFile(const fs::path& filePath) const
{
    return kVideoExtensions.find(getLowerExtension(filePath)) != kVideoExtensions.end();
}

bool MediaScanner::isImageFile(const fs::path& filePath) const
{
    return kImageExtensions.find(getLowerExtension(filePath)) != kImageExtensions.end();
}

std::string MediaScanner::getLowerExtension(const fs::path& filePath)
{
    std::string ext = filePath.extension().string();

    for (char& ch : ext) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    return ext;
}

std::string MediaScanner::escapeJson(const std::string& text)
{
    std::string escaped;
    escaped.reserve(text.size());

    for (char ch : text) {
        if (ch == '"') {
            escaped += "\\\"";
            continue;
        }

        if (ch == '\\') {
            escaped += "\\\\";
            continue;
        }

        escaped += ch;
    }

    return escaped;
}

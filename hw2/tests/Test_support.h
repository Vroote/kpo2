#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <system_error>

#include "application/Ports.h"

class RecordingExporter final : public IResultExporter {
public:
    void exportResults(const std::string &path, const std::vector<ResultLine> &lines) const override {
        ++calls;
        lastPath = path;
        lastLines = lines;
    }

    mutable int calls = 0;
    mutable std::string lastPath;
    mutable std::vector<ResultLine> lastLines;
};

class TempDirectory {
public:
    TempDirectory() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path()
                / ("pos-tests-" + std::to_string(stamp) + "-" + std::to_string(std::random_device{}()));
        std::filesystem::create_directory(path_);
    }

    ~TempDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    std::string file(const std::string &name = "results.csv") const { return (path_ / name).string(); }
    const std::filesystem::path &path() const { return path_; }

private:
    std::filesystem::path path_;
};

inline std::string readFile(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

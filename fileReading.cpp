#include "fileReading.hpp"

std::optional<fs::path> getFirstFile(const std::string& folderPath) {
    if (fs::exists(folderPath) && fs::is_directory(folderPath)) {
        for (const auto& entry : fs::directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                return entry.path(); // Returns the first regular file found
            }
        }
    }
    return std::nullopt; // Returns nothing if folder is empty or doesn't exist
}

std::optional<fs::path> nextFile(const std::string& folderPath, const fs::path& currentFile) {
    if (!fs::exists(folderPath) || !fs::is_directory(folderPath)) {
        return std::nullopt;
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(folderPath)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path());
        }
    }

    if (files.empty()) {
        return std::nullopt;
    }

    std::sort(files.begin(), files.end());

    auto it = std::find(files.begin(), files.end(), currentFile);
    if (it != files.end()) {
        auto nextIt = std::next(it);
        if (nextIt != files.end()) {
            return *nextIt;
        }
    }

    // If it's the last file (or not found), wrap around to the first file
    return files[0];
}

std::optional<fs::path> previousFile(const std::string& folderPath, const fs::path& currentFile) {
    if (!fs::exists(folderPath) || !fs::is_directory(folderPath)) {
        return std::nullopt;
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(folderPath)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path());
        }
    }

    if (files.empty()) {
        return std::nullopt;
    }

    std::sort(files.begin(), files.end());

    auto it = std::find(files.begin(), files.end(), currentFile);
    if (it != files.end()) {
        if (it != files.begin()) {
            return *std::prev(it);
        }
        else {
            // Wrap around to the last file if we are currently at the first file
            return files.back();
        }
    }

    // If current file isn't found, default to the last file
    return files.back();
}


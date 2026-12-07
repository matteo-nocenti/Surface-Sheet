#pragma once

#include "sfml.hpp"
#include <filesystem>
#include <iostream>
#include <optional>
#include <algorithm>
#include <vector>

namespace fs = std::filesystem;

std::optional<fs::path> getFirstFile(const std::string& folderPath);
std::optional<fs::path> nextFile(const std::string& folderPath, const fs::path& currentFile);
std::optional<fs::path> previousFile(const std::string& folderPath, const fs::path& currentFile);

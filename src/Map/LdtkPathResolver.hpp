#pragma once

#include <filesystem>
#include <string>

namespace LdtkPathResolver
{
[[nodiscard]] std::filesystem::path findProjectRoot(std::filesystem::path start);
[[nodiscard]] std::filesystem::path locateReadableFile(const std::filesystem::path& requested);
[[nodiscard]] std::filesystem::path resolveAssetPath(
    const std::filesystem::path& ldtkPath,
    const std::filesystem::path& projectRoot,
    const std::string& relPath);
}

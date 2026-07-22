#include "LdtkPathResolver.hpp"

#include <algorithm>
#include <system_error>
#include <vector>

namespace
{
bool pathExists(const std::filesystem::path& path)
{
    std::error_code error;
    return std::filesystem::exists(path, error);
}
}

namespace LdtkPathResolver
{
std::filesystem::path findProjectRoot(std::filesystem::path start)
{
    std::error_code error;
    start = std::filesystem::absolute(start, error);
    if (error)
    {
        return {};
    }

    if (std::filesystem::is_regular_file(start, error))
    {
        start = start.parent_path();
    }

    while (!start.empty())
    {
        if (pathExists(start / "SFML3.vcxproj"))
        {
            return start;
        }

        const std::filesystem::path parent = start.parent_path();
        if (parent == start)
        {
            break;
        }
        start = parent;
    }

    return {};
}

std::filesystem::path locateReadableFile(const std::filesystem::path& requested)
{
    const std::filesystem::path projectRoot = findProjectRoot(std::filesystem::current_path());
    if (!projectRoot.empty() && !requested.is_absolute())
    {
        const std::filesystem::path fromProjectRoot = projectRoot / requested;
        if (pathExists(fromProjectRoot))
        {
            return fromProjectRoot;
        }
    }

    if (pathExists(requested))
    {
        return requested;
    }

    const std::filesystem::path fromCwd = std::filesystem::current_path() / requested;
    if (pathExists(fromCwd))
    {
        return fromCwd;
    }

    return requested;
}

std::filesystem::path resolveAssetPath(
    const std::filesystem::path& ldtkPath,
    const std::filesystem::path& projectRoot,
    const std::string& relPath)
{
    if (relPath.empty())
    {
        return {};
    }

    std::vector<std::filesystem::path> candidates;
    const std::filesystem::path raw(relPath);
    if (raw.is_absolute())
    {
        candidates.push_back(raw);
    }
    else
    {
        candidates.push_back(ldtkPath.parent_path() / raw);
        candidates.push_back(std::filesystem::current_path() / raw);
    }

    std::string normalized = relPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    const std::string marker = "Assets/";
    const std::size_t assetsPos = normalized.find(marker);
    if (assetsPos != std::string::npos)
    {
        const std::filesystem::path assetsSuffix(normalized.substr(assetsPos));
        if (!projectRoot.empty())
        {
            candidates.push_back(projectRoot / assetsSuffix);
        }
        candidates.push_back(std::filesystem::current_path() / assetsSuffix);
    }

    for (const std::filesystem::path& candidate : candidates)
    {
        const std::filesystem::path clean = candidate.lexically_normal();
        if (pathExists(clean))
        {
            return clean;
        }
    }

    return candidates.empty() ? std::filesystem::path{} : candidates.front().lexically_normal();
}
}

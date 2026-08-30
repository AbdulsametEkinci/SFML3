#include "LdtkProjectSource.hpp"

#include "LdtkPathResolver.hpp"

#include <iostream>
#include <utility>

const SimpleJson::Value& LdtkProjectSource::root() const
{
    return m_root;
}

const std::filesystem::path& LdtkProjectSource::path() const
{
    return m_path;
}

const std::filesystem::path& LdtkProjectSource::projectRoot() const
{
    return m_projectRoot;
}

std::filesystem::path LdtkProjectSource::resolveAssetPath(
    const std::string& relativePath) const
{
    return LdtkPathResolver::resolveAssetPath(
        m_path,
        m_projectRoot,
        relativePath);
}

bool LdtkProjectLoader::loadFromFile(
    const std::string& path,
    LdtkProjectSource& outSource) const
{
    outSource = {};
    const std::filesystem::path resolvedPath =
        LdtkPathResolver::locateReadableFile(
            std::filesystem::path(path));

    SimpleJson::Value root;
    std::string error;
    if (!SimpleJson::parseFile(resolvedPath, root, error))
    {
        std::cerr << "[LDtkProjectLoader] " << error << "\n";
        return false;
    }

    outSource.m_root = std::move(root);
    outSource.m_path = resolvedPath;
    outSource.m_projectRoot =
        LdtkPathResolver::findProjectRoot(resolvedPath);
    return true;
}

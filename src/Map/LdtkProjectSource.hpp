#pragma once

#include "../Utility/SimpleJson.hpp"

#include <filesystem>
#include <string>

class LdtkProjectSource
{
public:
    [[nodiscard]] const SimpleJson::Value& root() const;
    [[nodiscard]] const std::filesystem::path& path() const;
    [[nodiscard]] const std::filesystem::path& projectRoot() const;
    [[nodiscard]] std::filesystem::path resolveAssetPath(
        const std::string& relativePath) const;

private:
    friend class LdtkProjectLoader;

    SimpleJson::Value m_root;
    std::filesystem::path m_path;
    std::filesystem::path m_projectRoot;
};

class LdtkProjectLoader
{
public:
    [[nodiscard]] bool loadFromFile(
        const std::string& path,
        LdtkProjectSource& outSource) const;
};

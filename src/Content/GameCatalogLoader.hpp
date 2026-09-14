#pragma once

#include "GameCatalog.hpp"

#include <filesystem>
#include <string>

namespace Content
{
class GameCatalogLoader
{
public:
    [[nodiscard]] bool load(
        const std::filesystem::path& projectRoot,
        GameCatalog& outCatalog,
        std::string& outError) const;
};
}

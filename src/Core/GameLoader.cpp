#include "GameLoader.hpp"

#include "../Map/LdtkWorldLoader.hpp"
#include "../Map/LdtkProjectSource.hpp"
#include "../Content/GameCatalogLoader.hpp"
#include "../Content/LevelCatalog.hpp"

#include <iostream>
#include <utility>

bool GameLoader::loadWorld(
    const std::filesystem::path& mapPath,
    Bootstrap::WorldBootstrapResult& outResult)
{
    LdtkProjectSource projectSource;
    if (!LdtkProjectLoader{}.loadFromFile(
            mapPath.string(),
            projectSource))
    {
        std::cerr << "[GameLoader] Failed to load LDtk project source\n";
        return false;
    }

    AuthoredWorldDto authored;
    if (!LdtkWorldLoader{}.build(
            projectSource,
            authored))
    {
        std::cerr << "[GameLoader] Failed to build authored world DTO\n";
        return false;
    }

    Content::GameCatalog catalog;
    std::string catalogError;
    if (!Content::GameCatalogLoader{}.load(
            projectSource.projectRoot(),
            catalog,
            catalogError))
    {
        std::cerr << catalogError << "\n";
        return false;
    }

    Content::AuthoredLevelFlowDefinition levelFlow;
    std::string levelError;
    const std::string levelId =
        projectSource.path().stem().string();
    if (!Content::LevelCatalogLoader{}.load(
            projectSource.projectRoot(),
            levelId,
            levelFlow,
            levelError))
    {
        std::cerr << levelError << "\n";
        return false;
    }

    if (!Bootstrap::WorldBootstrap{}.build(
            std::move(authored),
            catalog,
            levelFlow,
            outResult))
    {
        std::cerr << "[GameLoader] Failed to build world bootstrap\n";
        return false;
    }

    if (!outResult.world.entities().size())
    {
        std::cerr << "[GameLoader] No entities spawned\n";
        return false;
    }

    return true;
}

#include "GameLoader.hpp"

#include "../Map/LdtkWorldLoader.hpp"
#include "../Map/LdtkProjectSource.hpp"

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

    if (!Bootstrap::WorldBootstrap{}.build(
            std::move(authored),
            outResult))
    {
        std::cerr << "[GameLoader] Failed to build world bootstrap\n";
        return false;
    }

    if (!outResult.world.entities().records().size())
    {
        std::cerr << "[GameLoader] No entities spawned\n";
        return false;
    }

    return true;
}
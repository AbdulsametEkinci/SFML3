#include "src/Application/GameApplication.hpp"
#include "src/Bootstrap/WorldBootstrap.hpp"
#include "src/Map/LdtkWorldLoader.hpp"
#include "src/Rendering/AsepriteAnimationValidation.hpp"
#include "src/Validation/GameplayValidation.hpp"

#include <filesystem>
#include <string>
#include <utility>

int main(int argc, char** argv)
{
    const std::string command = argc > 1 ? argv[1] : "";
    const std::filesystem::path mapPath =
        argc > 2 ? argv[2] : "Assets/map.ldtk";

    if (command == "--validate-gameplay")
    {
        return Validation::validateGameplayCore() ? 0 : 1;
    }
    if (command == "--validate-animations")
    {
        return Rendering::validateAsepriteAnimationAssets() ? 0 : 1;
    }
    if (command == "--validate-map")
    {
        LdtkProjectSource projectSource;
        AuthoredWorldDto authored;
        if (!LdtkProjectLoader{}.loadFromFile(
                mapPath.string(),
                projectSource))
        {
            return 1;
        }
        if (!LdtkWorldLoader{}.build(
                projectSource,
                authored))
        {
            return 1;
        }
        Bootstrap::WorldBootstrapResult bootstrap;
        return Bootstrap::WorldBootstrap{}.build(
                   std::move(authored),
                   bootstrap)
                   ? 0
                   : 1;
    }
    if (!Rendering::validateAsepriteAnimationAssets())
    {
        return 1;
    }
    const std::filesystem::path gameplayMap =
        argc > 1 ? argv[1] : "Assets/map.ldtk";
    return Application::GameApplication{gameplayMap}.run();
}

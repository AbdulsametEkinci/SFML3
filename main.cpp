#include "src/Application/GameApplication.hpp"
#include "src/Map/LdtkWorldLoader.hpp"

#include <string>

int main(int argc, char** argv)
{
    const std::string command = argc > 1 ? argv[1] : "";
    if (command == "--validate-map")
    {
        LdtkProjectSource projectSource;
        MapRuntime map;
        HeroSpawn heroSpawn;
        if (!LdtkProjectLoader{}.loadFromFile(
                "Assets/map.ldtk",
                projectSource))
        {
            return 1;
        }
        return LdtkWorldLoader{}.build(
                   projectSource,
                   map,
                   heroSpawn)
                   ? 0
                   : 1;
    }
    return Application::GameApplication{}.run();
}

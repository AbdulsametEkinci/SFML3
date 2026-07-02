#pragma once

#include "MapRuntime.hpp"

#include <string>

class LdtkWorldLoader
{
public:
    [[nodiscard]] bool loadFromFile(const std::string& path, MapRuntime& outMap, HeroSpawn& outHeroSpawn);
};

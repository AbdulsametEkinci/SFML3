#pragma once

#include "LdtkProjectSource.hpp"
#include "MapRuntime.hpp"

class LdtkWorldLoader
{
public:
    [[nodiscard]] bool build(
        const LdtkProjectSource& source,
        MapRuntime& outMap,
        HeroSpawn& outHeroSpawn) const;
};

#pragma once

#include "MapParseShared.hpp"

struct MapRuntime;

class LdtkTerrainParser
{
public:
    [[nodiscard]] bool parse(
        const SimpleJson::Value& root,
        MapRuntime& outMap) const;
};

#pragma once

#include "MapParseShared.hpp"

#include <vector>

struct MapRuntime;
struct AuthoredEntityDto;
struct AuthoredRampDto;

class LdtkEntityParser
{
public:
    [[nodiscard]] bool parse(
        const SimpleJson::Value& root,
        MapRuntime& outMap,
        std::vector<AuthoredEntityDto>& outEntities,
        std::vector<AuthoredRampDto>& outRamps) const;
};

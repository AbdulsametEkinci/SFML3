#pragma once

#include "MapParseShared.hpp"

class LdtkProjectSource;
struct MapRuntime;
struct AuthoredRenderData;

class LdtkRenderParser
{
public:
    [[nodiscard]] bool parse(
        const LdtkProjectSource& source,
        const SimpleJson::Value& root,
        const MapRuntime& map,
        AuthoredRenderData& outRender) const;
};

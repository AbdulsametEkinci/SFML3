#include "LdtkWorldLoader.hpp"

#include "LdtkEntityParser.hpp"
#include "LdtkRenderParser.hpp"
#include "LdtkTerrainParser.hpp"

#include <iostream>

bool LdtkWorldLoader::build(
    const LdtkProjectSource& source,
    AuthoredWorldDto& outWorld) const
{
    outWorld = {};

    LdtkTerrainParser terrain;
    if (!terrain.parse(source.root(), outWorld.world))
    {
        return false;
    }

    LdtkRenderParser render;
    if (!render.parse(source, source.root(), outWorld.world, outWorld.render))
    {
        return false;
    }

    LdtkEntityParser entity;
    if (!entity.parse(source.root(), outWorld.world, outWorld.entities, outWorld.ramps))
    {
        std::cerr << "[LDtk] Entity authoring failed\n";
        return false;
    }

    return true;
}

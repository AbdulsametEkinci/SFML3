#pragma once

#include "RenderScene.hpp"
#include "../Map/AuthoredWorldDto.hpp"

namespace Content
{
class GameCatalog;
}

namespace Rendering
{
class RenderSceneBuilder
{
public:
    [[nodiscard]] bool build(
        const AuthoredWorldDto& authored,
        const Content::GameCatalog& catalog,
        RenderScene& outScene) const;
};
}

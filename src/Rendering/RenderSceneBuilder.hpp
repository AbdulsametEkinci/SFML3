#pragma once

#include "RenderScene.hpp"
#include "../Map/AuthoredWorldDto.hpp"

namespace Rendering
{
class RenderSceneBuilder
{
public:
    [[nodiscard]] bool build(
        const AuthoredWorldDto& authored,
        RenderScene& outScene) const;
};
}

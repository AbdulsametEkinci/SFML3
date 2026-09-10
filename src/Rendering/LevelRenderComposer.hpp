#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
class LevelRenderComposer
{
public:
    [[nodiscard]] RenderQueue compose(
        const RenderScene& scene,
        const RenderPlan& plan,
        const sf::FloatRect& visibleBounds) const;
};
}

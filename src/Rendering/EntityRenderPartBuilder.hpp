#pragma once

#include "RenderPlan.hpp"

#include <vector>

namespace Rendering
{
struct EntityRenderPartSet
{
    std::vector<EntityRenderPart> parts;
    std::vector<RenderActor> unresolvedActors;
};

// Splits each entity visual at its LDtk pivot. Every produced part owns its
// clipped source rectangle and its own bottom-edge sorting offset.
class EntityRenderPartBuilder
{
public:
    [[nodiscard]] EntityRenderPartSet build(
        const std::vector<RenderActor>& actors) const;
};
}

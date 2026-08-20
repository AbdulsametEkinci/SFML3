#pragma once

#include "EntityAnimationCatalog.hpp"
#include "SpritePartition.hpp"

namespace Rendering
{
struct EntityVisualDefinition
{
    EntityAnimationDefinition animation;
    SpritePartitionProfile spritePartition;
};

[[nodiscard]] const EntityVisualDefinition&
entityVisualDefinition(EntityKind kind);
}

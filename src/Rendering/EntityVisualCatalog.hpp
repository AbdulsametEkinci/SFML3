#pragma once

#include "EntityAnimationCatalog.hpp"
#include "SpritePartitionProfile.hpp"

namespace Rendering
{
struct EntityVisualDefinition
{
    EntityAnimationDefinition animation;
    SpritePartitionProfile spritePartition;
};

}

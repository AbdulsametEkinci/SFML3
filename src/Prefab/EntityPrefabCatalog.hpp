#pragma once

#include "../Entity/EntityProfile.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/HealthComponent.hpp"
#include "../Rendering/EntityAnimationCatalog.hpp"
#include "../Rendering/SpritePartition.hpp"
#include "../UI/EntityUiProfile.hpp"

#include <optional>

namespace Prefabs
{
// A prefab is immutable authoring data shared by every runtime instance of
// one EntityKind. LDtk instance data may still override these defaults (for
// example, an authored tile-mask collider overrides the default ellipse).
struct EntityPrefab
{
    EntityKind kind = EntityKind::Unknown;
    PhysicsComponentDefinition physics;
    std::optional<MovementComponentDefinition> movement;
    std::optional<AttackProfile> attack;
    std::optional<HealthComponentDefinition> health;
    Rendering::EntityAnimationDefinition animation;
    Rendering::SpritePartitionProfile spritePartition;
    UI::EntityUiProfile worldUi;
    std::optional<BuildingComponentDefinition> building;
};

[[nodiscard]] const EntityPrefab& entityPrefab(EntityKind kind);
}

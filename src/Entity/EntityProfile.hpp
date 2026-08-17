#pragma once

#include "Collider.hpp"
#include "EntityKind.hpp"

#include <optional>

struct EntityProfile
{
    EntityKind kind = EntityKind::Unknown;
    bool movingUnit = false;
    std::optional<EllipseCollider> defaultCollider;
};

[[nodiscard]] const EntityProfile& entityProfile(EntityKind kind);

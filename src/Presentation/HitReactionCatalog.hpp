#pragma once

#include "../Entity/EntityKind.hpp"

#include <optional>

namespace Presentation
{
enum class HitReactionStyle
{
    None,
    TreeSway,
    SheepBounce,
    GoldImpact,
};

[[nodiscard]] std::optional<HitReactionStyle>
hitReactionStyleForKind(EntityKind kind);
}

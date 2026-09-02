#include "HitReactionCatalog.hpp"

namespace
{
constexpr Presentation::HitReactionStyle
styleForTree(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Tree1:
    case EntityKind::Tree2:
    case EntityKind::Tree3:
    case EntityKind::Tree4:
        return Presentation::HitReactionStyle::TreeSway;
    default:
        return Presentation::HitReactionStyle::None;
    }
}

constexpr Presentation::HitReactionStyle
styleForGold(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Gold1:
    case EntityKind::Gold2:
    case EntityKind::Gold3:
    case EntityKind::Gold4:
    case EntityKind::Gold5:
    case EntityKind::Gold6:
        return Presentation::HitReactionStyle::GoldImpact;
    default:
        return Presentation::HitReactionStyle::None;
    }
}
}

namespace Presentation
{
std::optional<HitReactionStyle>
hitReactionStyleForKind(EntityKind kind)
{
    if (kind == EntityKind::Sheep)
    {
        return HitReactionStyle::SheepBounce;
    }
    if (styleForTree(kind) != HitReactionStyle::None)
    {
        return HitReactionStyle::TreeSway;
    }
    if (styleForGold(kind) != HitReactionStyle::None)
    {
        return HitReactionStyle::GoldImpact;
    }
    return std::nullopt;
}
}

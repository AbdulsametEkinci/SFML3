#include "DefenceResolver.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;

sf::Vector2f normalized(sf::Vector2f value)
{
    const float length = std::sqrt(
        value.x * value.x + value.y * value.y);
    return length > 0.001f
               ? value / length
               : sf::Vector2f{};
}
}

namespace Gameplay
{
DefenceResolution DefenceResolver::resolve(
    EntityKind attackerKind,
    EntityId target,
    sf::Vector2f attackDirection,
    AttackImpactDelivery delivery,
    const ComponentRegistry& components) const
{
    const DefenceComponent* defence = components.getDefence(target);
    const ActionComponent* action = components.getAction(target);
    const FacingComponent* facing = components.getFacing(target);
    if (!defence || !action || !facing ||
        action->state() != ActionState::Defending)
    {
        return {};
    }

    const DefenceProfile& profile = defence->profile;
    const sf::Vector2f incoming = normalized(-attackDirection);
    if (incoming == sf::Vector2f{})
    {
        return {};
    }
    const sf::Vector2f guardDirection =
        profile.orientation == AreaOrientationPolicy::EightWay
            ? facingDirectionVector(facing->direction())
            : (facing->horizontal() == HorizontalFacing::Left
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f});
    const float halfArcRadians =
        std::clamp(profile.guardArcDegrees, 0.0f, 360.0f) *
        pi / 360.0f;
    const float alignment =
        guardDirection.x * incoming.x +
        guardDirection.y * incoming.y;
    if (alignment < std::cos(halfArcRadians))
    {
        return {};
    }

    const DefenceImpactResponseProfile* response =
        delivery == AttackImpactDelivery::Direct
            ? &profile.direct
            : &profile.projectile;
    for (const DefenceMatchupProfile& matchup : profile.matchups)
    {
        if (matchup.attackerKind != attackerKind)
        {
            continue;
        }
        if (delivery == AttackImpactDelivery::Direct && matchup.direct)
        {
            response = &*matchup.direct;
        }
        else if (delivery == AttackImpactDelivery::Projectile &&
                 matchup.projectile)
        {
            response = &*matchup.projectile;
        }
        break;
    }
    return {
        true,
        response->blocks,
        profile.damageReduction,
        response->knockbackMultiplier,
    };
}
}

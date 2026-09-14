#include "DamageResolver.hpp"

#include <algorithm>

namespace Gameplay
{
DamageResolution DamageResolver::resolve(
    EntityKind attackerKind,
    EntityId target,
    sf::Vector2f attackDirection,
    AttackImpactDelivery delivery,
    float fallbackDamage,
    const ComponentRegistry& components) const
{
    float incomingDamage = std::max(fallbackDamage, 0.0f);
    if (const DamageReceiverComponent* receiver =
            components.getDamageReceiver(target))
    {
        const auto found = std::find_if(
            receiver->profile.byAttacker.begin(),
            receiver->profile.byAttacker.end(),
            [attackerKind](const IncomingDamageRule& rule)
            {
                return rule.attackerKind == attackerKind;
            });
        if (found != receiver->profile.byAttacker.end())
        {
            incomingDamage = found->damage;
        }
    }

    const DefenceResolution defence = DefenceResolver{}.resolve(
        attackerKind,
        target,
        attackDirection,
        delivery,
        components);
    const float resolvedDamage = defence.blocked
        ? 0.0f
        : std::max(incomingDamage - defence.damageReduction, 0.0f);
    return {incomingDamage, resolvedDamage, defence};
}
}

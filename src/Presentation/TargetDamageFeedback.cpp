#include "TargetDamageFeedback.hpp"

#include "../Entity/EntityKind.hpp"

#include <optional>

namespace Presentation
{
void TargetDamageFeedback::reset()
{
    m_buffer.clear();
}

void TargetDamageFeedback::connect(
    GameplayEventPublisher& publisher)
{
    publisher.subscribeDamaged(
        [this](const Gameplay::EntityDamagedEvent& event)
        {
            handleDamaged(event);
        });
}

void TargetDamageFeedback::handleDamaged(
    const Gameplay::EntityDamagedEvent& event)
{
    if (!event.target)
    {
        return;
    }

    HitReactionStyle style = HitReactionStyle::None;
    if (event.targetKind == EntityKind::Sheep)
    {
        // Sheep keeps its authored bounce (squash-stretch + reddish tint)
        // instead of inheriting the combat shake used by hero/lancer.
        style = HitReactionStyle::SheepBounce;
    }
    else if (isUnitKind(event.targetKind))
    {
        style = HitReactionStyle::CombatHit;
    }
    else if (const auto authored =
                 hitReactionStyleForKind(event.targetKind))
    {
        style = *authored;
    }
    if (style == HitReactionStyle::None)
    {
        return;
    }

    const float directionSign =
        event.direction.x < 0.0f ? -1.0f : 1.0f;
    m_buffer.addReaction(event.target, style, directionSign);
}

void TargetDamageFeedback::update(float dt)
{
    m_buffer.update(dt);
}

void TargetDamageFeedback::apply(RenderSnapshot& snapshot) const
{
    m_buffer.apply(snapshot);
}
}

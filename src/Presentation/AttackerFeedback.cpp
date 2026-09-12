#include "AttackerFeedback.hpp"

#include "../Entity/EntityKind.hpp"

namespace Presentation
{
void AttackerFeedback::reset()
{
    m_buffer.clear();
}

void AttackerFeedback::connect(
    GameplayEventPublisher& publisher)
{
    publisher.subscribeImpact(
        [this](const Gameplay::AttackImpactEvent& event)
        {
            handleImpact(event);
        });
}

void AttackerFeedback::handleImpact(
    const Gameplay::AttackImpactEvent& event)
{
    if (!event.attacker ||
        event.delivery == Gameplay::AttackImpactDelivery::Projectile)
    {
        return;
    }
    const float directionSign =
        event.direction.x < 0.0f ? -1.0f : 1.0f;
    m_buffer.addReaction(
        event.attacker,
        HitReactionStyle::AttackAction,
        directionSign);
}

void AttackerFeedback::update(float dt)
{
    m_buffer.update(dt);
}

void AttackerFeedback::apply(RenderSnapshot& snapshot) const
{
    m_buffer.apply(snapshot);
}
}

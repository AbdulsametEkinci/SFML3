#include "TargetDamageFeedback.hpp"

#include "../Entity/EntityKind.hpp"

#include <optional>

namespace Presentation
{
void TargetDamageFeedback::reset()
{
    m_buffer.clear();
}

void TargetDamageFeedback::setProfiles(
    const std::vector<Rendering::EntityHitReactionProfile>& profiles)
{
    m_styles.fill(std::nullopt);
    for (const Rendering::EntityHitReactionProfile& profile : profiles)
    {
        const std::size_t index =
            static_cast<std::size_t>(profile.kind);
        if (index < m_styles.size())
        {
            m_styles[index] = profile.style;
        }
    }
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

    const std::size_t index =
        static_cast<std::size_t>(event.targetKind);
    const HitReactionStyle style =
        index < m_styles.size() && m_styles[index]
            ? *m_styles[index]
            : HitReactionStyle::None;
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

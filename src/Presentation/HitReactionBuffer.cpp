#include "HitReactionBuffer.hpp"

#include <SFML/Graphics/Color.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace
{
constexpr float treeSwayDuration = 0.28f;
constexpr float treeSwayDegrees = 3.5f;
constexpr float sheepBounceDuration = 0.24f;
constexpr float goldImpactDuration = 0.10f;
constexpr float combatHitDuration = 0.16f;
constexpr float combatHitShake = 2.5f;
constexpr float pi = 3.14159265358979323846f;

Presentation::VisualTransform sampleTreeSway(
    float elapsed,
    float directionSign)
{
    const float normalized = std::clamp(
        elapsed / treeSwayDuration,
        0.0f,
        1.0f);
    const float remaining = 1.0f - normalized;
    const float dampedWave =
        std::sin(normalized * pi * 3.0f) *
        remaining * remaining;

    Presentation::VisualTransform result;
    result.rotationDegrees =
        directionSign * treeSwayDegrees * dampedWave;
    return result;
}

Presentation::VisualTransform sampleSheepBounce(float elapsed)
{
    const float normalized = std::clamp(
        elapsed / sheepBounceDuration,
        0.0f,
        1.0f);
    const float bounce =
        std::sin(normalized * pi * 2.0f) *
        (1.0f - normalized);

    Presentation::VisualTransform result;
    result.scale = {
        1.0f - 0.24f * bounce,
        1.0f + 0.18f * bounce,
    };
    return result;
}

float smoothStep(float value)
{
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return clamped * clamped * (3.0f - 2.0f * clamped);
}

float goldImpactStrength(float elapsed)
{
    const float normalized = std::clamp(
        elapsed / goldImpactDuration,
        0.0f,
        1.0f);
    return normalized < 0.5f
               ? smoothStep(normalized * 2.0f)
               : 1.0f - smoothStep((normalized - 0.5f) * 2.0f);
}

Presentation::VisualTransform sampleGoldImpact(float elapsed)
{
    const float strength = goldImpactStrength(elapsed);

    Presentation::VisualTransform result;
    result.scale = {
        1.0f + 0.0225f * strength,
        1.0f - 0.0625f * strength,
    };
    return result;
}

sf::Color sampleGoldImpactTint(float elapsed)
{
    const float strength = goldImpactStrength(elapsed);
    const auto greenBlue = static_cast<std::uint8_t>(std::lround(
        255.0f - 38.0f * strength));
    return {255, greenBlue, greenBlue, 255};
}

sf::Color sampleDamageTint(float elapsed)
{
    const float normalized = std::clamp(
        elapsed / sheepBounceDuration,
        0.0f,
        1.0f);
    const float strength = std::sin(normalized * pi);
    const auto greenBlue = static_cast<std::uint8_t>(std::lround(
        255.0f - 100.0f * strength));
    return {255, greenBlue, greenBlue, 255};
}

Presentation::VisualTransform sampleCombatHit(
    float elapsed,
    float directionSign)
{
    const float normalized = std::clamp(
        elapsed / combatHitDuration,
        0.0f,
        1.0f);
    const float strength = std::sin(normalized * pi);
    Presentation::VisualTransform result;
    result.rotationDegrees =
        directionSign * combatHitShake * strength;
    return result;
}

sf::Color sampleCombatHitTint(float elapsed)
{
    const float normalized = std::clamp(
        elapsed / combatHitDuration,
        0.0f,
        1.0f);
    const float strength = std::sin(normalized * pi);
    const auto greenBlue = static_cast<std::uint8_t>(std::lround(
        255.0f - 180.0f * strength));
    return {255, greenBlue, greenBlue, 255};
}

float reactionDuration(Presentation::HitReactionStyle style)
{
    switch (style)
    {
    case Presentation::HitReactionStyle::TreeSway:
        return treeSwayDuration;
    case Presentation::HitReactionStyle::GoldImpact:
        return goldImpactDuration;
    case Presentation::HitReactionStyle::CombatHit:
    case Presentation::HitReactionStyle::AttackAction:
        return combatHitDuration;
    case Presentation::HitReactionStyle::SheepBounce:
    case Presentation::HitReactionStyle::None:
    default:
        return sheepBounceDuration;
    }
}
}

namespace Presentation
{
void HitReactionBuffer::clear()
{
    m_reactions.clear();
}

void HitReactionBuffer::addReaction(
    EntityId entity,
    HitReactionStyle style,
    float directionSign)
{
    const auto active = std::find_if(
        m_reactions.begin(),
        m_reactions.end(),
        [entity](const HitReaction& reaction)
        {
            return reaction.entity == entity;
        });
    if (active != m_reactions.end())
    {
        active->style = style;
        active->directionSign = directionSign;
        active->elapsed = 0.0f;
        return;
    }
    m_reactions.push_back({entity, style, directionSign, 0.0f});
}

void HitReactionBuffer::update(float dt)
{
    const float elapsed = std::max(dt, 0.0f);
    for (HitReaction& reaction : m_reactions)
    {
        reaction.elapsed += elapsed;
    }
    m_reactions.erase(
        std::remove_if(
            m_reactions.begin(),
            m_reactions.end(),
            [](const HitReaction& reaction)
            {
                return reaction.elapsed >=
                       reactionDuration(reaction.style);
            }),
        m_reactions.end());
}

void HitReactionBuffer::apply(RenderSnapshot& snapshot) const
{
    for (RenderEntityState& entity : snapshot.entities)
    {
        const auto active = std::find_if(
            m_reactions.begin(),
            m_reactions.end(),
            [&entity](const HitReaction& reaction)
            {
                return reaction.entity == entity.id;
            });
        if (active == m_reactions.end())
        {
            continue;
        }

        switch (active->style)
        {
        case HitReactionStyle::TreeSway:
            entity.visualTransform = sampleTreeSway(
                active->elapsed,
                active->directionSign);
            break;
        case HitReactionStyle::SheepBounce:
            entity.visualTransform = sampleSheepBounce(active->elapsed);
            entity.tint = sampleDamageTint(active->elapsed);
            break;
        case HitReactionStyle::CombatHit:
            entity.visualTransform = sampleCombatHit(
                active->elapsed,
                active->directionSign);
            entity.tint = sampleCombatHitTint(active->elapsed);
            break;
        case HitReactionStyle::AttackAction:
            entity.visualTransform = sampleCombatHit(
                active->elapsed,
                active->directionSign);
            break;
        case HitReactionStyle::GoldImpact:
            entity.visualTransform = sampleGoldImpact(active->elapsed);
            entity.tint = sampleGoldImpactTint(active->elapsed);
            break;
        case HitReactionStyle::None:
        default:
            break;
        }
    }
}
}

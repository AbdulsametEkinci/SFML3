#include "VisualFeedbackSystem.hpp"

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
constexpr float pi = 3.14159265358979323846f;

bool isTree(EntityKind kind)
{
    return kind == EntityKind::Tree1 ||
           kind == EntityKind::Tree2 ||
           kind == EntityKind::Tree3 ||
           kind == EntityKind::Tree4;
}

bool isGoldStone(EntityKind kind)
{
    return kind == EntityKind::Gold1 ||
           kind == EntityKind::Gold2 ||
           kind == EntityKind::Gold3 ||
           kind == EntityKind::Gold4 ||
           kind == EntityKind::Gold5 ||
           kind == EntityKind::Gold6;
}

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
}

namespace Presentation
{
void VisualFeedbackSystem::reset()
{
    m_hitReactions.clear();
}

void VisualFeedbackSystem::consume(
    const Gameplay::GameplayEventBuffer& events)
{
    for (const Gameplay::GameplayEvent& event : events)
    {
        const auto* damaged =
            std::get_if<Gameplay::EntityDamagedEvent>(&event);
        if (!damaged || !damaged->target)
        {
            continue;
        }

        std::optional<HitReactionStyle> style;
        if (isTree(damaged->targetKind))
        {
            style = HitReactionStyle::TreeSway;
        }
        else if (damaged->targetKind == EntityKind::Sheep)
        {
            style = HitReactionStyle::SheepBounce;
        }
        else if (isGoldStone(damaged->targetKind))
        {
            style = HitReactionStyle::GoldImpact;
        }
        if (!style)
        {
            continue;
        }

        const float directionSign =
            damaged->direction.x < 0.0f ? -1.0f : 1.0f;
        const auto active = std::find_if(
            m_hitReactions.begin(),
            m_hitReactions.end(),
            [damaged](const HitReaction& reaction)
            {
                return reaction.entity == damaged->target;
            });
        if (active != m_hitReactions.end())
        {
            active->style = *style;
            active->directionSign = directionSign;
            active->elapsed = 0.0f;
            continue;
        }
        m_hitReactions.push_back(
            {damaged->target, *style, directionSign, 0.0f});
    }
}

void VisualFeedbackSystem::update(float dt)
{
    const float elapsed = std::max(dt, 0.0f);
    for (HitReaction& reaction : m_hitReactions)
    {
        reaction.elapsed += elapsed;
    }
    m_hitReactions.erase(
        std::remove_if(
            m_hitReactions.begin(),
            m_hitReactions.end(),
            [](const HitReaction& reaction)
            {
                float duration = sheepBounceDuration;
                if (reaction.style == HitReactionStyle::TreeSway)
                {
                    duration = treeSwayDuration;
                }
                else if (reaction.style == HitReactionStyle::GoldImpact)
                {
                    duration = goldImpactDuration;
                }
                return reaction.elapsed >= duration;
            }),
        m_hitReactions.end());
}

void VisualFeedbackSystem::apply(RenderSnapshot& snapshot) const
{
    for (RenderEntityState& entity : snapshot.entities)
    {
        const auto active = std::find_if(
            m_hitReactions.begin(),
            m_hitReactions.end(),
            [&entity](const HitReaction& reaction)
            {
                return reaction.entity == entity.id;
            });
        if (active == m_hitReactions.end())
        {
            continue;
        }

        if (active->style == HitReactionStyle::TreeSway)
        {
            entity.visualTransform = sampleTreeSway(
                active->elapsed,
                active->directionSign);
        }
        else if (active->style == HitReactionStyle::SheepBounce)
        {
            entity.visualTransform =
                sampleSheepBounce(active->elapsed);
            entity.tint = sampleDamageTint(active->elapsed);
        }
        else
        {
            entity.visualTransform =
                sampleGoldImpact(active->elapsed);
            entity.tint = sampleGoldImpactTint(active->elapsed);
        }
    }
}
}

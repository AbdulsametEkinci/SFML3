#include "ArrowProjectileSystem.hpp"
#include "../Gameplay/ProjectileTrajectory.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
constexpr float embedDuration = 0.12f;
constexpr float fadeDuration = 0.60f;
constexpr float embedDepth = 24.0f;
constexpr float trailFadeDuration = 0.16f;

struct TrailProfile
{
    float headDelay = 0.0f;
    float tailDelay = 0.0f;
    float headWidth = 0.0f;
    float tailWidth = 0.0f;
    std::uint8_t headOpacity = 0;
    std::uint8_t tailOpacity = 0;
};

constexpr TrailProfile trailProfile{
    0.010f, 0.080f, 5.0f, 1.4f, 255, 180};
constexpr std::size_t trailPointsPerDash = 5;

float smoothStep(float value)
{
    const float t = std::clamp(value, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float length = std::sqrt(value.x * value.x + value.y * value.y);
    return length > 0.0f ? value / length : sf::Vector2f{};
}
}

namespace Presentation
{
void ArrowProjectileSystem::reset()
{
    m_active.clear();
}

void ArrowProjectileSystem::connect(GameplayEventPublisher& publisher)
{
    publisher.subscribeProjectileLaunched(
        [this](const Gameplay::ProjectileLaunchedEvent& event)
        {
            handleLaunched(event);
        });
    publisher.subscribeProjectileImpacted(
        [this](const Gameplay::ProjectileImpactedEvent& event)
        {
            handleImpacted(event);
        });
}

void ArrowProjectileSystem::handleLaunched(
    const Gameplay::ProjectileLaunchedEvent& event)
{
    if (event.kind != ProjectileKind::Arrow)
    {
        return;
    }

    const int renderLevel = std::max(
        {event.sourceLevel, event.sourceDepth, event.targetDepth}) + 1;
    m_active.push_back(
        {
            event.projectileId,
            event.sourcePosition,
            event.targetPosition,
            {},
            {},
            event.arcHeight,
            std::max(event.flightDuration, 0.01f),
            0.0f,
            0.0f,
            1.0f,
            renderLevel,
            false,
        });

}

void ArrowProjectileSystem::handleImpacted(
    const Gameplay::ProjectileImpactedEvent& event)
{
    if (event.kind != ProjectileKind::Arrow)
    {
        return;
    }

    const auto arrow = std::find_if(
        m_active.begin(),
        m_active.end(),
        [&event](const ActiveArrow& candidate)
        {
            return candidate.projectileId == event.projectileId;
        });
    if (arrow == m_active.end())
    {
        return;
    }

    arrow->impactPosition = event.position;
    arrow->impactDirection = event.direction;
    arrow->impactProgress = std::clamp(
        event.flightProgress,
        0.0f,
        1.0f);
    arrow->flightElapsed =
        arrow->flightDuration * arrow->impactProgress;
    arrow->impactElapsed = 0.0f;
    arrow->impacted = true;
}

void ArrowProjectileSystem::update(float dt)
{
    const float elapsed = std::max(dt, 0.0f);
    for (ActiveArrow& arrow : m_active)
    {
        if (arrow.impacted)
        {
            arrow.impactElapsed += elapsed;
        }
        else
        {
            arrow.flightElapsed = std::min(
                arrow.flightElapsed + elapsed,
                arrow.flightDuration);
        }
    }
    m_active.erase(
        std::remove_if(
            m_active.begin(),
            m_active.end(),
            [](const ActiveArrow& arrow)
            {
                return arrow.impacted &&
                       arrow.impactElapsed >=
                           embedDuration + fadeDuration;
            }),
        m_active.end());
}

void ArrowProjectileSystem::apply(RenderSnapshot& snapshot) const
{
    snapshot.arrows.clear();
    snapshot.arrows.reserve(m_active.size());
    snapshot.trails.reserve(snapshot.trails.size() + m_active.size());
    for (const ActiveArrow& arrow : m_active)
    {
        const float flightProgress = std::clamp(
            arrow.impacted
                ? arrow.impactProgress
                : arrow.flightElapsed / arrow.flightDuration,
            0.0f,
            1.0f);
        const float embedProgress = arrow.impacted
                                        ? smoothStep(
                                              arrow.impactElapsed /
                                              embedDuration)
                                        : 0.0f;
        const float fadeProgress = std::clamp(
            (arrow.impactElapsed -
             (arrow.impacted ? embedDuration : 0.0f)) /
                fadeDuration,
            0.0f,
            1.0f);
        const sf::Vector2f tangent = arrow.impacted
                                         ? arrow.impactDirection
                                         : Gameplay::ProjectileTrajectory::tangentAt(
                                               arrow.startCenter,
                                               arrow.targetCenter,
                                               arrow.arcHeight,
                                               flightProgress);
        const sf::Vector2f flightCenter = arrow.impacted
                                             ? arrow.impactPosition
                                             : Gameplay::ProjectileTrajectory::positionAt(
                                                   arrow.startCenter,
                                                   arrow.targetCenter,
                                                   arrow.arcHeight,
                                                   flightProgress);
        const sf::Vector2f center = flightCenter +
            normalized(tangent) * (embedDepth * embedProgress);
        const float rotation = std::atan2(tangent.y, tangent.x) *
                               180.0f / 3.14159265358979323846f;
        const float sortY = flightCenter.y;
        snapshot.arrows.push_back(
            {
                center - sf::Vector2f{32.0f, 32.0f},
                rotation,
                sortY,
                arrow.renderLevel,
                embedProgress,
                1.0f - fadeProgress,
            });

        const float trailFade = 1.0f - std::clamp(
            arrow.impactElapsed / trailFadeDuration,
            0.0f,
            1.0f);
        const float headElapsed =
            arrow.flightElapsed - trailProfile.headDelay;
        if (trailFade <= 0.0f || headElapsed <= 0.0f)
        {
            continue;
        }

        const float tailElapsed = std::max(
            arrow.flightElapsed - trailProfile.tailDelay,
            0.0f);
        TrailRibbonState ribbon;
        ribbon.sortY = sortY;
        ribbon.level = arrow.renderLevel;
        ribbon.points.reserve(trailPointsPerDash);
        for (std::size_t pointIndex = 0;
             pointIndex < trailPointsPerDash;
             ++pointIndex)
        {
            const float along =
                static_cast<float>(pointIndex) /
                static_cast<float>(trailPointsPerDash - 1);
            const float sampleElapsed =
                tailElapsed + (headElapsed - tailElapsed) * along;
            const float sampleProgress = std::clamp(
                sampleElapsed / arrow.flightDuration,
                0.0f,
                1.0f);
            const float width =
                trailProfile.tailWidth +
                (trailProfile.headWidth - trailProfile.tailWidth) * along;
            const float opacity =
                (static_cast<float>(trailProfile.tailOpacity) +
                 static_cast<float>(
                     trailProfile.headOpacity - trailProfile.tailOpacity) *
                     along) *
                trailFade;
            ribbon.points.push_back(
                {
                    Gameplay::ProjectileTrajectory::positionAt(
                        arrow.startCenter,
                        arrow.targetCenter,
                        arrow.arcHeight,
                        sampleProgress),
                    width,
                    sf::Color{
                        255,
                        255,
                        255,
                        static_cast<std::uint8_t>(std::lround(
                            std::clamp(opacity, 0.0f, 255.0f))),
                    },
                });
        }
        snapshot.trails.push_back(std::move(ribbon));
    }
}
}

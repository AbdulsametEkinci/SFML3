#include "WorldCamera.hpp"

#include <algorithm>
#include <cmath>

namespace
{
sf::Vector2f validLogicalSize(sf::Vector2f size)
{
    return {
        std::max(size.x, 1.0f),
        std::max(size.y, 1.0f),
    };
}

float clampedAxisCenter(
    float requestedCenter,
    float worldStart,
    float worldLength,
    float viewLength)
{
    if (worldLength <= viewLength)
    {
        return worldStart + worldLength * 0.5f;
    }

    const float halfView = viewLength * 0.5f;
    return std::clamp(
        requestedCenter,
        worldStart + halfView,
        worldStart + worldLength - halfView);
}
}

namespace Rendering
{
WorldCamera::WorldCamera(WorldCameraSettings settings)
    : m_settings(settings),
      m_view(sf::FloatRect(
          {0.0f, 0.0f},
          validLogicalSize(settings.logicalSize)))
{
    m_settings.logicalSize = validLogicalSize(m_settings.logicalSize);
    m_worldBounds = {
        {0.0f, 0.0f},
        m_settings.logicalSize,
    };
    m_center = m_settings.logicalSize * 0.5f;
    synchronizeView();
}

void WorldCamera::setWorldBounds(sf::FloatRect worldBounds)
{
    if (worldBounds.size.x <= 0.0f || worldBounds.size.y <= 0.0f)
    {
        return;
    }

    m_worldBounds = worldBounds;
    m_center = clampCenter(m_center);
    synchronizeView();
}

void WorldCamera::snapTo(sf::Vector2f target)
{
    m_center = clampCenter(target);
    synchronizeView();
}

void WorldCamera::update(sf::Vector2f target, float dt)
{
    const sf::Vector2f desiredCenter = clampCenter(target);
    if (m_settings.followSharpness <= 0.0f)
    {
        m_center = desiredCenter;
    }
    else
    {
        const float elapsed = std::max(dt, 0.0f);
        const float blend =
            1.0f - std::exp(-m_settings.followSharpness * elapsed);
        m_center += (desiredCenter - m_center) * blend;
        m_center = clampCenter(m_center);
    }
    synchronizeView();
}

void WorldCamera::fitToWindow(sf::Vector2u windowSize)
{
    if (windowSize.x == 0 || windowSize.y == 0)
    {
        return;
    }

    const float windowAspect =
        static_cast<float>(windowSize.x) /
        static_cast<float>(windowSize.y);
    const float viewAspect =
        m_settings.logicalSize.x / m_settings.logicalSize.y;

    sf::FloatRect viewport{{0.0f, 0.0f}, {1.0f, 1.0f}};
    if (windowAspect > viewAspect)
    {
        viewport.size.x = viewAspect / windowAspect;
        viewport.position.x = (1.0f - viewport.size.x) * 0.5f;
    }
    else if (windowAspect < viewAspect)
    {
        viewport.size.y = windowAspect / viewAspect;
        viewport.position.y = (1.0f - viewport.size.y) * 0.5f;
    }
    m_view.setViewport(viewport);
}

const sf::View& WorldCamera::view() const
{
    return m_view;
}

sf::FloatRect WorldCamera::visibleWorldBounds() const
{
    return {
        m_view.getCenter() - m_view.getSize() * 0.5f,
        m_view.getSize(),
    };
}

sf::Vector2f WorldCamera::clampCenter(sf::Vector2f center) const
{
    return {
        clampedAxisCenter(
            center.x,
            m_worldBounds.position.x,
            m_worldBounds.size.x,
            m_settings.logicalSize.x),
        clampedAxisCenter(
            center.y,
            m_worldBounds.position.y,
            m_worldBounds.size.y,
            m_settings.logicalSize.y),
    };
}

void WorldCamera::synchronizeView()
{
    sf::Vector2f renderedCenter = m_center;
    if (m_settings.snapToPixels)
    {
        renderedCenter.x = std::round(renderedCenter.x);
        renderedCenter.y = std::round(renderedCenter.y);
    }
    m_view.setCenter(renderedCenter);
    m_view.setSize(m_settings.logicalSize);
}
}

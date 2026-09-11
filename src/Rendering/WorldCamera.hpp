#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>

namespace Rendering
{
struct WorldCameraSettings
{
    sf::Vector2f logicalSize{1920.0f, 1080.0f};
    float followSharpness = 10.0f;
    bool snapToPixels = true;
};

class WorldCamera
{
public:
    explicit WorldCamera(WorldCameraSettings settings = {});

    void setWorldBounds(sf::FloatRect worldBounds);
    void snapTo(sf::Vector2f target);
    void update(sf::Vector2f target, float dt);
    void fitToWindow(sf::Vector2u windowSize);

    [[nodiscard]] const sf::View& view() const;
    [[nodiscard]] sf::FloatRect visibleWorldBounds() const;

private:
    [[nodiscard]] sf::Vector2f clampCenter(sf::Vector2f center) const;
    void synchronizeView();

    WorldCameraSettings m_settings;
    sf::View m_view;
    sf::FloatRect m_worldBounds;
    sf::Vector2f m_center;
};
}

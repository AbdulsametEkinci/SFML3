#pragma once

#include <SFML/System/Vector2.hpp>

class KnockbackComponent
{
public:
    KnockbackComponent(sf::Vector2f displacement, float duration);

    [[nodiscard]] bool active() const;
    [[nodiscard]] sf::Vector2f nextDisplacement(float dt) const;
    void advance(float dt);

private:
    sf::Vector2f m_displacement;
    float m_duration = 0.0f;
    float m_elapsed = 0.0f;
};

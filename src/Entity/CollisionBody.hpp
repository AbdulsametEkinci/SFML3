#pragma once

#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

class CollisionBody
{
public:
    CollisionBody(CollisionShape shape, sf::FloatRect localRect, sf::Vector2f scale);

    [[nodiscard]] sf::FloatRect worldRect(sf::Vector2f position) const;
    [[nodiscard]] CollisionShape shape() const;

private:
    CollisionShape m_shape = CollisionShape::Rectangle;
    sf::FloatRect m_localRect;
};

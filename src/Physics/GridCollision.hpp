#pragma once

#include "../Entity/Hero.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>

namespace GridCollision
{
[[nodiscard]] bool canOccupyRect(const sf::FloatRect& rect, const CollisionMask& mask, int gridSize);
void moveHeroWithCollision(Hero& hero, float dt, const CollisionMask& mask, int gridSize);
}

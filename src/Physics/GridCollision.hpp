#pragma once

#include "../Entity/Hero.hpp"
#include "../Entity/StaticEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <memory>
#include <vector>

namespace GridCollision
{
[[nodiscard]] bool canOccupyRect(const sf::FloatRect& rect, const CollisionMask& mask, int gridSize);
void moveHeroWithCollision(
    Hero& hero,
    float dt,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities);
}

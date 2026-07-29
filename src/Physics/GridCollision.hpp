#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <memory>
#include <vector>

namespace GridCollision
{
[[nodiscard]] bool canOccupyRect(const sf::FloatRect& rect, const CollisionMask& mask, int gridSize);
[[nodiscard]] bool areaHitsBlockedCells(
    const sf::FloatRect& rect,
    CollisionShape shape,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<GridPos>& ignoredCells = {},
    const CollisionMask* walkableOverrideMask = nullptr);
[[nodiscard]] bool overlapsSceneEntity(
    const BaseEntity& entity,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker = nullptr);
[[nodiscard]] bool canOccupyWorldArea(
    const BaseEntity& entity,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker = nullptr);
void moveEntityWithCollision(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const BaseEntity* extraBlocker = nullptr);
void moveHeroWithCollision(
    Hero& hero,
    float dt,
    const CollisionMask& mask,
    int gridSize,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities);
}

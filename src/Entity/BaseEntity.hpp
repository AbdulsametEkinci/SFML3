#pragma once

#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

class BaseEntity
{
public:
    virtual ~BaseEntity() = default;

    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderTarget& target) const = 0;

    [[nodiscard]] sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f position);
    [[nodiscard]] const EntitySpatialState& getSpatialState() const;
    [[nodiscard]] EntitySpatialState& spatialState();
    [[nodiscard]] int getCollisionLevel() const;
    [[nodiscard]] int getRenderLevel() const;
    void setCollisionLevel(int level);
    void setRenderLevel(int level);
    [[nodiscard]] LineSegment getWorldLevelOffset() const;

    [[nodiscard]] virtual sf::FloatRect getWorldVisualRect() const = 0;
    [[nodiscard]] virtual sf::FloatRect getWorldCollisionRect() const = 0;
    [[nodiscard]] virtual CollisionShape getCollisionShape() const = 0;
    [[nodiscard]] virtual float getSortY() const = 0;
    [[nodiscard]] virtual int getCurrentLevel() const = 0;
    virtual void setCurrentLevel(int level) = 0;
    [[nodiscard]] virtual bool blocksMovement() const = 0;

protected:
    sf::Vector2f m_position;
    EntitySpatialState m_spatialState;
};

#pragma once

#include "BaseEntity.hpp"
#include "CollisionBody.hpp"
#include "../Map/MapRuntime.hpp"

class Hero : public BaseEntity
{
public:
    explicit Hero(const HeroSpawn& spawn);

    void update(float dt) override;

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] CollisionShape getCollisionShape() const override;
    [[nodiscard]] int getCurrentLevel() const override;
    void setCurrentLevel(int level) override;
    [[nodiscard]] bool blocksMovement() const override;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] float getSpeed() const;

private:
    CollisionBody m_collision;
    sf::Vector2f m_velocity;
    float m_speed = 220.0f;
};

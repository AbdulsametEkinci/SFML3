#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

class Hero : public BaseEntity
{
public:
    explicit Hero(const HeroSpawn& spawn);

    void update(float dt) override;
    [[nodiscard]] bool isMovingUnit() const override;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] float getSpeed() const;

private:
    sf::Vector2f m_velocity;
    float m_speed = 220.0f;
};

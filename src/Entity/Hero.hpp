#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

class Hero : public BaseEntity
{
public:
    explicit Hero(const HeroSpawn& spawn);

    void update(float dt) override;
    [[nodiscard]] EntityKind getKind() const override;
    [[nodiscard]] bool isMovingUnit() const override;
    [[nodiscard]] float getMovementSpeed() const override;
    [[nodiscard]] bool tryStartAttack(
        std::optional<sf::Vector2f> inputDirection) override;

private:
    float m_speed = 220.0f;
};

#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <cstddef>
#include <string>
#include <vector>

class SceneEntity : public BaseEntity
{
public:
    explicit SceneEntity(const EntitySpawn& spawn);

    void update(float dt) override;
    [[nodiscard]] bool isMovingUnit() const override;

    [[nodiscard]] EntityKind getKind() const override;
    [[nodiscard]] float getMovementSpeed() const override;
    [[nodiscard]] bool tryStartAttack(
        std::optional<sf::Vector2f> inputDirection) override;
    [[nodiscard]] sf::Vector2f routeVelocity(float dt);

private:
    EntityKind m_kind = EntityKind::Unknown;
    std::vector<sf::Vector2f> m_movementPoints;
    std::size_t m_nextMovementPoint = 0;
    float m_routeSpeed = 140.0f;
};

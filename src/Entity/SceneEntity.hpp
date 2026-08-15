#pragma once

#include "BaseEntity.hpp"
#include "CollisionBody.hpp"
#include "../Map/MapRuntime.hpp"

#include <optional>
#include <string>

class SceneEntity : public BaseEntity
{
public:
    explicit SceneEntity(const EntitySpawn& spawn);

    void update(float dt) override;

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] CollisionShape getCollisionShape() const override;
    [[nodiscard]] int getCurrentLevel() const override;
    void setCurrentLevel(int level) override;
    [[nodiscard]] bool blocksMovement() const override;
    [[nodiscard]] const std::string& getIdentifier() const;
    [[nodiscard]] bool hasRampPoints() const;
    [[nodiscard]] std::optional<RampPointData> getWorldRampPoints() const;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;

    void setSpeed(float speed);
    [[nodiscard]] float getSpeed() const;

private:
    std::string m_identifier;
    CollisionBody m_collision;
    sf::Vector2f m_geometryScale{1.0f, 1.0f};
    sf::Vector2f m_visualLocalOrigin;
    std::optional<RampPointData> m_rampPoints;
    sf::Vector2f m_velocity;
    float m_speed = 80.0f;
    bool m_blocksMovement = true;
};

#pragma once

#include "AnimationPlayback.hpp"
#include "Collider.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <string>

class BaseEntity
{
public:
    virtual ~BaseEntity() = default;

    virtual void update(float dt) = 0;
    [[nodiscard]] virtual bool isMovingUnit() const;
    [[nodiscard]] virtual float getMovementSpeed() const;

    [[nodiscard]] sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f position);
    [[nodiscard]] int getCurrentLevel() const;
    void setCurrentLevel(int level);
    [[nodiscard]] const std::optional<EllipseCollider>& getCollider() const;
    [[nodiscard]] const std::optional<TileMaskCollider>&
    getTileMaskCollider() const;
    [[nodiscard]] const std::optional<std::string>& getActiveRampId() const;
    void setActiveRampId(std::optional<std::string> rampId);
    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] const Animation::Playback& getAnimationPlayback() const;

protected:
    void setCollider(EllipseCollider collider);
    void setTileMaskCollider(TileMaskCollider collider);
    void updateAnimation(float dt);

    sf::Vector2f m_position;
    int m_currentLevel = 0;

private:
    std::optional<EllipseCollider> m_collider;
    std::optional<TileMaskCollider> m_tileMaskCollider;
    std::optional<std::string> m_activeRampId;
    sf::Vector2f m_velocity;
    Animation::Playback m_animationPlayback;
};

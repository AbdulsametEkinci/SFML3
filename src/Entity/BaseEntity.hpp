#pragma once

#include "AnimationPlayback.hpp"
#include "BuildingComponent.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"
#include "HealthComponent.hpp"
#include "InteractionArea.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <string>

class BaseEntity
{
public:
    virtual ~BaseEntity() = default;

    virtual void update(float dt) = 0;
    [[nodiscard]] virtual EntityKind getKind() const;
    [[nodiscard]] virtual bool isMovingUnit() const;
    [[nodiscard]] virtual float getMovementSpeed() const;
    [[nodiscard]] virtual bool tryStartAttack(
        std::optional<sf::Vector2f> inputDirection = std::nullopt);
    [[nodiscard]] bool canAcceptMovementInput() const;

    [[nodiscard]] sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f position);
    [[nodiscard]] int getCurrentLevel() const;
    void setCurrentLevel(int level);
    [[nodiscard]] const std::optional<EllipseCollider>& getCollider() const;
    [[nodiscard]] const std::optional<TileMaskCollider>&
    getTileMaskCollider() const;
    [[nodiscard]] const std::optional<InteractionArea>&
    getInteractionArea() const;
    [[nodiscard]] const std::optional<HealthComponent>& getHealth() const;
    [[nodiscard]] const std::optional<BuildingComponent>&
    getBuilding() const;
    void completeConstruction();
    [[nodiscard]] const std::optional<std::string>& getActiveRampId() const;
    void setActiveRampId(std::optional<std::string> rampId);
    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] const Animation::Playback& getAnimationPlayback() const;
    void beginKnockback(sf::Vector2f displacement, float duration);
    [[nodiscard]] bool hasKnockback() const;
    [[nodiscard]] sf::Vector2f nextKnockbackDisplacement(float dt) const;
    void advanceKnockback(float dt);

protected:
    void setCollider(EllipseCollider collider);
    void setTileMaskCollider(TileMaskCollider collider);
    void setInteractionArea(InteractionArea area);
    void setHealth(HealthComponent health);
    void setBuilding(BuildingComponent building);
    void updateAnimation(float dt);
    [[nodiscard]] bool startAttackAnimation(
        float duration,
        std::optional<sf::Vector2f> inputDirection = std::nullopt);

    sf::Vector2f m_position;
    int m_currentLevel = 0;

private:
    std::optional<EllipseCollider> m_collider;
    std::optional<TileMaskCollider> m_tileMaskCollider;
    std::optional<InteractionArea> m_interactionArea;
    std::optional<HealthComponent> m_health;
    std::optional<BuildingComponent> m_building;
    struct KnockbackMotion
    {
        sf::Vector2f displacement;
        float duration = 0.0f;
        float elapsed = 0.0f;
    };

    std::optional<KnockbackMotion> m_knockback;
    std::optional<std::string> m_activeRampId;
    sf::Vector2f m_velocity;
    Animation::Playback m_animationPlayback;
};

#pragma once

#include "AnimationClip.hpp"
#include "AnimationPlayer.hpp"
#include "BaseEntity.hpp"
#include "CollisionBody.hpp"
#include "SpriteRenderer.hpp"
#include "../Map/MapRuntime.hpp"

#include <memory>
#include <optional>
#include <string>

class SceneEntity : public BaseEntity
{
public:
    struct AnimationSet
    {
        Animation::Clip idle;
        Animation::Clip move;
    };

    SceneEntity(const EntitySpawn& spawn, std::shared_ptr<const sf::Texture> texture);

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    [[nodiscard]] sf::FloatRect getWorldVisualRect() const override;
    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] CollisionShape getCollisionShape() const override;
    [[nodiscard]] float getSortY() const override;
    [[nodiscard]] int getCurrentLevel() const override;
    void setCurrentLevel(int level) override;
    [[nodiscard]] bool blocksMovement() const override;
    [[nodiscard]] const std::string& getIdentifier() const;
    [[nodiscard]] std::optional<RampId> getRampId() const;
    [[nodiscard]] bool hasTraversalSurface() const;
    [[nodiscard]] std::optional<TraversalSurface> getWorldTraversalSurface() const;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;

    void setSpeed(float speed);
    [[nodiscard]] float getSpeed() const;

    void setAnimations(AnimationSet animations);

private:
    [[nodiscard]] const Animation::Clip& activeMovementClip() const;
    void applyAnimationFrame();

    std::string m_identifier;
    SpriteRenderer m_renderer;
    CollisionBody m_collision;
    sf::Vector2f m_scale{1.0f, 1.0f};
    sf::Vector2f m_standingLocalOffset;
    std::optional<TraversalSurface> m_traversalSurface;
    std::optional<RampId> m_rampId;
    AnimationSet m_animations;
    Animation::Player m_animationPlayer;
    sf::Vector2f m_velocity;
    float m_speed = 80.0f;
    bool m_hasAnimations = false;
    bool m_blocksMovement = true;
};

#pragma once

#include "AnimationClip.hpp"
#include "AnimationPlayer.hpp"
#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Texture.hpp>

#include <memory>

class Hero : public BaseEntity
{
public:
    struct AnimationSet
    {
        Animation::Clip idle;
        Animation::Clip run;
        Animation::Clip guard;
        Animation::Clip attack1;
        Animation::Clip attack2;
    };

    Hero(const HeroSpawn& spawn, std::shared_ptr<const sf::Texture> texture);

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] CollisionShape getCollisionShape() const override;
    [[nodiscard]] float getSortY() const override;
    [[nodiscard]] int getCurrentLevel() const override;
    void setCurrentLevel(int level) override;
    [[nodiscard]] bool blocksMovement() const override;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] float getSpeed() const;
    void setAnimations(AnimationSet animations);

    int currentLevel = 0;

private:
    [[nodiscard]] const Animation::Clip& activeMovementClip() const;
    void applyAnimationFrame();
    [[nodiscard]] sf::Vector2f drawPosition() const;

    std::shared_ptr<const sf::Texture> m_texture;
    sf::IntRect m_textureRect;
    sf::Vector2f m_scale{1.0f, 1.0f};
    sf::Vector2f m_spawnVisualSize;
    AnimationSet m_animations;
    Animation::Player m_animationPlayer;
    CollisionShape m_collisionShape = CollisionShape::Rectangle;
    sf::FloatRect m_collisionLocalRect;
    sf::Vector2f m_velocity;
    float m_speed = 220.0f;
};

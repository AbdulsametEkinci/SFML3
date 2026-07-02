#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Texture.hpp>

class Hero : public BaseEntity
{
public:
    Hero(const HeroSpawn& spawn, const sf::Texture* texture);

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] float getSortY() const override;

    void setVelocity(sf::Vector2f velocity);
    [[nodiscard]] sf::Vector2f getVelocity() const;
    [[nodiscard]] float getSpeed() const;

    int currentLevel = 0;

private:
    const sf::Texture* m_texture = nullptr;
    sf::IntRect m_textureRect;
    sf::FloatRect m_collisionLocalRect;
    sf::Vector2f m_velocity;
    float m_speed = 220.0f;
};

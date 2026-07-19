#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Texture.hpp>

#include <string>

class StaticEntity : public BaseEntity
{
public:
    StaticEntity(const EntitySpawn& spawn, const sf::Texture* texture);

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    [[nodiscard]] sf::FloatRect getWorldCollisionRect() const override;
    [[nodiscard]] CollisionShape getCollisionShape() const override;
    [[nodiscard]] float getSortY() const override;

    [[nodiscard]] int getCurrentLevel() const;
    [[nodiscard]] const std::string& getIdentifier() const;

private:
    std::string m_identifier;
    int m_currentLevel = 0;
    const sf::Texture* m_texture = nullptr;
    sf::IntRect m_textureRect;
    sf::Vector2f m_scale{1.0f, 1.0f};
    sf::Vector2f m_standingLocalOffset;
    CollisionShape m_collisionShape = CollisionShape::Rectangle;
    sf::FloatRect m_collisionLocalRect;
};

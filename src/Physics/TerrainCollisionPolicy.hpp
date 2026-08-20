#pragma once

#include "../World/TerrainCollisionMap.hpp"
#include "../Entity/BaseEntity.hpp"

class TerrainCollisionPolicy
{
public:
    explicit TerrainCollisionPolicy(const TerrainCollisionMap& terrain);

    [[nodiscard]] bool allowsAtLevel(
        const BaseEntity& entity,
        sf::Vector2f position,
        int level,
        const RampGeometry* rampOverride = nullptr) const;
    bool pushOutAtLevel(
        const BaseEntity& entity,
        int level,
        const RampGeometry* rampOverride,
        sf::Vector2f& position) const;

private:
    const TerrainCollisionMap& m_terrain;
};

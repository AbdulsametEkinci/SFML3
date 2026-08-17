#pragma once

#include "TerrainCollisionMap.hpp"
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

private:
    const TerrainCollisionMap& m_terrain;
};

#pragma once

#include "CollisionBody.hpp"
#include "../World/TerrainCollisionMap.hpp"

class TerrainCollisionPolicy
{
public:
    explicit TerrainCollisionPolicy(const TerrainCollisionMap& terrain);

    [[nodiscard]] bool allowsAtLevel(
        const CollisionBodyView& body,
        sf::Vector2f position,
        int level,
        const RampTraversalGeometry* rampOverride = nullptr) const;
    bool pushOutAtLevel(
        const CollisionBodyView& body,
        int level,
        const RampTraversalGeometry* rampOverride,
        sf::Vector2f& position) const;

private:
    const TerrainCollisionMap& m_terrain;
};

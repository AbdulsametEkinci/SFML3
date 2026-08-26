#pragma once

#include "CollisionBody.hpp"
#include "EntityCollisionPolicy.hpp"
#include "TerrainCollisionPolicy.hpp"

#include <vector>

class CollisionWorld
{
public:
    CollisionWorld(
        const TerrainCollisionMap& terrain,
        const std::vector<RampTraversalGeometry>& ramps,
        std::vector<CollisionBodyView> bodies);

    [[nodiscard]] CollisionProjection projectPosition(
        const CollisionQuery& query) const;
    [[nodiscard]] int collisionLevel(EntityId entity) const;
    void updateBody(const CollisionBodyView& body);
    void removeBody(EntityId entity);

private:
    [[nodiscard]] bool canOccupy(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    [[nodiscard]] const CollisionBodyView* findBody(
        EntityId entity) const;

    std::vector<CollisionBodyView> m_bodies;
    RampTraversalSystem m_rampTraversal;
    TerrainCollisionPolicy m_terrainCollision;
    EntityCollisionPolicy m_entityCollision;
};

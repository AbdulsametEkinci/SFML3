#pragma once

#include "CollisionBody.hpp"
#include "EntityCollisionPolicy.hpp"
#include "TerrainCollisionPolicy.hpp"

#include <cstdint>
#include <unordered_map>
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
    [[nodiscard]] bool allowsPosition(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    [[nodiscard]] bool allowsTerrainPosition(
        const CollisionBodyView& body,
        sf::Vector2f position,
        int level) const;
    // Static navigation helper (no dynamic entities). Ramp corridors are
    // excluded completely: a ramp may only be entered by an explicit
    // high-level portal route, never by an ordinary same-level A* edge.
    [[nodiscard]] bool allowsNavigationTransition(
        const CollisionBodyView& body,
        sf::Vector2f position,
        int level) const;
    [[nodiscard]] const std::vector<CollisionBodyView>& bodies() const;
    [[nodiscard]] int collisionLevel(EntityId entity) const;
    // Geometric ramp metadata lookup for navigation-side occupancy probes.
    [[nodiscard]] const RampTraversalGeometry* rampById(RampId id) const;
    [[nodiscard]] bool overlapsRamp(
        const CollisionBodyView& body,
        sf::Vector2f position,
        RampId ramp) const;
    void updateBody(const CollisionBodyView& body);
    void removeBody(EntityId entity);

private:
    [[nodiscard]] bool canOccupy(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    [[nodiscard]] const CollisionBodyView* findBody(
        EntityId entity) const;
    // Rebuilds m_bodyIndex from m_bodies (O(N)); called when the vector
    // shrinks so the cached positions stay valid.
    void rebuildIndex();

    std::vector<CollisionBodyView> m_bodies;
    // EntityId::value -> index into m_bodies for O(1) lookups.
    std::unordered_map<std::uint32_t, std::size_t> m_bodyIndex;
    RampTraversalSystem m_rampTraversal;
    TerrainCollisionPolicy m_terrainCollision;
    EntityCollisionPolicy m_entityCollision;
};

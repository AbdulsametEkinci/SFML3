#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/System/Vector2.hpp>

#include <map>
#include <vector>

class TraversalSystem
{
public:
    void clear();
    void registerRampSurfaces(const std::vector<RampSurface>& rampSurfaces);
    void registerSurface(SceneEntity& entity);
    void cancel(BaseEntity& entity);

    [[nodiscard]] bool moveIfActive(BaseEntity& entity, sf::Vector2f velocity, float dt);
    [[nodiscard]] bool tryEnter(BaseEntity& entity, sf::Vector2f velocity, float dt);
    void commitActiveMove(BaseEntity& entity);
    [[nodiscard]] bool hitsGroundBarrier(const BaseEntity& entity) const;
    [[nodiscard]] const BaseEntity* renderAfterAnchor(const BaseEntity& actor) const;
    [[nodiscard]] const RampSurface* activeRampSurface(const BaseEntity& actor) const;

private:
    struct RegisteredSurface
    {
        const RampSurface* ramp = nullptr;
        SceneEntity* entity = nullptr;
    };

    struct ActiveTraversal
    {
        RampId rampId = 0;
        const RampSurface* ramp = nullptr;
        const SceneEntity* anchor = nullptr;
        int entryLevel = 0;
    };

    [[nodiscard]] const RampSurface* findRamp(RampId rampId) const;
    [[nodiscard]] const RegisteredSurface* findEntry(const BaseEntity& entity, sf::Vector2f velocity, float dt) const;
    void moveOnSurface(BaseEntity& entity, sf::Vector2f velocity, float dt, const TraversalSurface& surface) const;
    void updateCollisionLevel(
        BaseEntity& entity,
        const TraversalSurface& surface,
        const RampSurface& ramp) const;
    void updateExit(BaseEntity& entity, ActiveTraversal& traversal);

    std::vector<const RampSurface*> m_runtimeSurfaces;
    std::vector<RegisteredSurface> m_surfaces;
    std::map<const BaseEntity*, ActiveTraversal> m_active;
};

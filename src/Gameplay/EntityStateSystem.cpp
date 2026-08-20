#include "EntityStateSystem.hpp"

namespace Gameplay
{
void EntityStateSystem::update(EntityRegistry& entities, float dt) const
{
    for (const EntityRegistry::Record& record : entities.records())
    {
        if (record.entity)
        {
            BaseEntity& entity = *record.entity;
            const sf::Vector2f velocity = entity.motion()
                                                ? entity.motion()->velocity
                                                : sf::Vector2f{};
            entity.animation().update(dt, velocity);
            entity.action().update(dt);
        }
    }
}
}

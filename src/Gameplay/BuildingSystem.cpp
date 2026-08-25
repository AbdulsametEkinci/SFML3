#include "BuildingSystem.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <iostream>

namespace
{
float squaredDistanceToRect(sf::Vector2f point, sf::FloatRect rect)
{
    const float nearestX = std::clamp(
        point.x,
        rect.position.x,
        rect.position.x + rect.size.x);
    const float nearestY = std::clamp(
        point.y,
        rect.position.y,
        rect.position.y + rect.size.y);
    const sf::Vector2f delta{point.x - nearestX, point.y - nearestY};
    return delta.x * delta.x + delta.y * delta.y;
}
}

namespace Gameplay
{
BuildingSystem::BuildingSystem(EntityRegistry& entities)
    : m_entities(entities)
{
}

void BuildingSystem::completeNearby(const IntentBuffer& intents) const
{
    for (const Intent& intent : intents)
    {
        if (const auto* build = std::get_if<BuildIntent>(&intent))
        {
            apply(*build);
        }
    }
}

void BuildingSystem::apply(const BuildIntent& intent) const
{
    BaseEntity* builder = m_entities.find(intent.actor);
    if (!builder)
    {
        return;
    }

    for (const EntityRegistry::Record& record : m_entities.records())
    {
        if (!record.entity || record.id == intent.actor)
        {
            continue;
        }

        std::optional<BuildingComponent>& building =
            record.entity->building();
        if (!building || building->isConstructed())
        {
            continue;
        }

        const sf::FloatRect worldPlacementBounds{
            record.entity->transform().position +
                building->placementBounds().position,
            building->placementBounds().size,
        };
        const float allowedDistance = building->interactionDistance();
        if (squaredDistanceToRect(
                builder->transform().position,
                worldPlacementBounds) <= allowedDistance * allowedDistance)
        {
            building->completeConstruction();
            std::cout << "[Building] Constructed entity="
                      << record.id.value << "\n";
        }
    }
}
}

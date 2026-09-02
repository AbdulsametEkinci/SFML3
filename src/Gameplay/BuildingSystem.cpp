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
BuildingSystem::BuildingSystem(
    EntityRegistry& entities,
    ComponentRegistry& components)
    : m_entities(entities)
    , m_components(components)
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
    if (!m_entities.contains(intent.actor))
    {
        return;
    }

    const sf::Vector2f builderPosition =
        m_components.getTransform(intent.actor)->position;

    for (const EntityId id : m_entities.ids())
    {
        if (id == intent.actor)
        {
            continue;
        }

        BuildingComponent* building = m_components.getBuilding(id);
        if (!building || building->isConstructed())
        {
            continue;
        }

        const sf::FloatRect worldPlacementBounds{
            m_components.getTransform(id)->position +
                building->placementBounds().position,
            building->placementBounds().size,
        };
        const float allowedDistance = building->interactionDistance();
        if (squaredDistanceToRect(
                builderPosition,
                worldPlacementBounds) <= allowedDistance * allowedDistance)
        {
            building->completeConstruction();
            std::cout << "[Building] Constructed entity="
                      << id.value << "\n";
        }
    }
}
}

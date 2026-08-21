#include "GameSession.hpp"

#include <utility>

namespace Gameplay
{
bool GameSession::initialize(
    MapRuntime map,
    TerrainCollisionMap terrainCollision)
{
    m_loaded = false;
    m_controls.clear();
    m_selection = {};
    m_buildingPlacement = {};
    m_pendingIntents.clear();
    if (!m_world.initialize(
            std::move(map),
            std::move(terrainCollision)))
    {
        return false;
    }

    const EntityRegistry& entities = m_world.entities();
    m_controls.assign(
        ControlSlot::Primary,
        entities.findFirstId(EntityKind::Hero));
    m_controls.assign(
        ControlSlot::DebugUnit,
        entities.findFirstId(EntityKind::Lancer));
    if (!controlledEntity(ControlSlot::Primary))
    {
        return false;
    }

    m_simulation.initialize(m_world);
    m_loaded = true;
    return true;
}

void GameSession::update(
    float dt,
    const Input::InputSnapshot& input)
{
    if (!m_loaded || dt <= 0.0f)
    {
        return;
    }

    m_simulation.update(
        m_world,
        m_controls,
        input,
        m_pendingIntents,
        m_selection,
        m_buildingPlacement,
        dt);
    m_pendingIntents.clear();
}

void GameSession::enqueue(Intent intent)
{
    if (m_loaded)
    {
        m_pendingIntents.push_back(std::move(intent));
    }
}

World::GameWorld& GameSession::world()
{
    return m_world;
}

const World::GameWorld& GameSession::world() const
{
    return m_world;
}

EntityId GameSession::controlledEntity(ControlSlot slot) const
{
    return m_controls.entity(slot);
}

const SelectionState& GameSession::selection() const
{
    return m_selection;
}

const BuildingPlacementState& GameSession::buildingPlacement() const
{
    return m_buildingPlacement;
}

void GameSession::cancelBuildingPlacement()
{
    m_buildingPlacement.reset();
}
}

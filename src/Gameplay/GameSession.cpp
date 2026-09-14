#include "GameSession.hpp"

#include <utility>

namespace Gameplay
{
bool GameSession::initialize(
    World::GameWorld world,
    ResourceWorkCatalog resourceWork,
    LevelFlowDefinition levelFlow)
{
    m_loaded = false;
    m_controls.clear();
    m_selection = {};
    m_buildingPlacement = {};
    m_resources = {};
    m_frameEvents.clear();
    m_pendingIntents.clear();
    m_resourceAssignment = {};
    m_dialogueSession = {};
    m_levelProgress = {};
    m_levelFlow = std::move(levelFlow);
    m_world = std::move(world);

    const EntityRegistry& entities = m_world.entities();
    m_controls.assign(
        ControlSlot::Primary,
        entities.findFirstId(EntityKind::Hero));
    m_controls.assign(
        ControlSlot::DebugUnit,
        entities.findFirstId(EntityKind::Lancer));
    m_controls.assign(
        ControlSlot::ArcherPreview,
        entities.findFirstId(EntityKind::Archer));
    if (!controlledEntity(ControlSlot::Primary))
    {
        return false;
    }

    m_simulation.initialize(m_world, std::move(resourceWork));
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

    m_frameEvents.clear();
    m_simulation.update(
        m_world,
        {
            m_controls,
            input,
            m_pendingIntents,
            dt,
        },
        {
            m_selection,
            m_buildingPlacement,
            m_resources,
            m_frameEvents,
            m_resourceAssignment,
            m_dialogueSession,
        });
    m_levelFlowSystem.apply(
        m_levelFlow,
        m_levelProgress,
        m_resources,
        m_frameEvents);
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

const ResourceStockpile& GameSession::resources() const
{
    return m_resources;
}

const GameplayEventBuffer& GameSession::events() const
{
    return m_frameEvents;
}

bool GameSession::isDialogueActive() const
{
    return m_dialogueSession.active();
}

void GameSession::cancelBuildingPlacement()
{
    m_buildingPlacement.reset();
}
}

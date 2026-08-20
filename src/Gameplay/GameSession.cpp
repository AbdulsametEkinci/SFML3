#include "GameSession.hpp"

#include <utility>

namespace Gameplay
{
bool GameSession::initialize(
    MapRuntime map,
    const HeroSpawn& heroSpawn)
{
    m_loaded = false;
    m_controls.clear();
    if (!m_world.initialize(std::move(map), heroSpawn))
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

    m_simulation.update(m_world, m_controls, input, dt);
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

std::optional<sf::Vector2f> GameSession::controlledPosition(
    ControlSlot slot) const
{
    const BaseEntity* entity =
        m_world.entities().find(controlledEntity(slot));
    return entity
               ? std::optional<sf::Vector2f>{entity->transform().position}
               : std::nullopt;
}

}

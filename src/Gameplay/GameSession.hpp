#pragma once

#include "ControlAssignments.hpp"
#include "SimulationPipeline.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../World/GameWorld.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Gameplay
{
// Owns one loaded simulation session and its control assignments. It has no
// window, UI, camera, texture, or draw responsibility.
class GameSession
{
public:
    [[nodiscard]] bool initialize(
        MapRuntime map,
        const HeroSpawn& heroSpawn);

    void update(float dt, const Input::InputSnapshot& input);

    [[nodiscard]] World::GameWorld& world();
    [[nodiscard]] const World::GameWorld& world() const;
    [[nodiscard]] EntityId controlledEntity(ControlSlot slot) const;
    [[nodiscard]] std::optional<sf::Vector2f> controlledPosition(
        ControlSlot slot) const;

private:
    World::GameWorld m_world;
    ControlAssignments m_controls;
    SimulationPipeline m_simulation;
    bool m_loaded = false;
};
}

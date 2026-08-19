#pragma once

#include "GameplayCommand.hpp"
#include "AttackResolver.hpp"
#include "../Entity/EntityRegistry.hpp"
#include "../Physics/EntityMovementResolver.hpp"

#include <vector>

class GameplayCommandProcessor
{
public:
    GameplayCommandProcessor(
        const CollisionWorld& collisionWorld,
        const EntityRegistry& entities);

    void process(
        const std::vector<GameplayCommand>& commands,
        float dt) const;

private:
    void execute(const MoveCommand& command, float dt) const;
    void execute(const AttackCommand& command, float dt) const;
    void execute(const KnockbackCommand& command, float dt) const;
    void execute(const BuildCommand& command) const;

    const EntityRegistry& m_entities;
    EntityMovementResolver m_movementResolver;
    AttackResolver m_attackResolver;
};

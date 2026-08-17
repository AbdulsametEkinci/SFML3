#pragma once

#include "GameplayCommand.hpp"
#include "../Physics/EntityMovementResolver.hpp"

#include <vector>

class GameplayCommandProcessor
{
public:
    explicit GameplayCommandProcessor(const CollisionWorld& collisionWorld);

    void process(
        const std::vector<GameplayCommand>& commands,
        float dt) const;

private:
    void execute(const MoveCommand& command, float dt) const;

    EntityMovementResolver m_movementResolver;
};

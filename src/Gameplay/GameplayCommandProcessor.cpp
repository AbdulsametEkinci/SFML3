#include "GameplayCommandProcessor.hpp"

#include <algorithm>
#include <cmath>

namespace
{
sf::Vector2f clampDirection(sf::Vector2f direction)
{
    const float length = std::sqrt(
        direction.x * direction.x + direction.y * direction.y);
    return length > 1.0f ? direction / length : direction;
}
}

GameplayCommandProcessor::GameplayCommandProcessor(
    const CollisionWorld& collisionWorld)
    : m_movementResolver(collisionWorld)
{
}

void GameplayCommandProcessor::process(
    const std::vector<GameplayCommand>& commands,
    float dt) const
{
    for (const GameplayCommand& command : commands)
    {
        std::visit(
            [this, dt](const auto& concreteCommand)
            {
                execute(concreteCommand, dt);
            },
            command);
    }
}

void GameplayCommandProcessor::execute(
    const MoveCommand& command,
    float dt) const
{
    if (!command.actor || !command.actor->isMovingUnit())
    {
        return;
    }

    const sf::Vector2f velocity =
        clampDirection(command.direction) *
        command.actor->getMovementSpeed();
    command.actor->setVelocity(velocity);
    if (dt > 0.0f && (velocity.x != 0.0f || velocity.y != 0.0f))
    {
        (void)m_movementResolver.move(*command.actor, velocity, dt);
    }
}

#include "GameplayCommandProcessor.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
sf::Vector2f clampDirection(sf::Vector2f direction)
{
    const float length = std::sqrt(
        direction.x * direction.x + direction.y * direction.y);
    return length > 1.0f ? direction / length : direction;
}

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

GameplayCommandProcessor::GameplayCommandProcessor(
    const CollisionWorld& collisionWorld,
    const EntityRegistry& entities)
    : m_entities(entities),
      m_movementResolver(collisionWorld),
      m_attackResolver(collisionWorld, entities)
{
}

void GameplayCommandProcessor::process(
    const std::vector<GameplayCommand>& commands,
    float dt) const
{
    // Action state transitions have priority over locomotion. Input may
    // produce both commands in one frame, but gameplay policy decides which
    // one is accepted.
    for (const GameplayCommand& command : commands)
    {
        if (const auto* attack = std::get_if<AttackCommand>(&command))
        {
            execute(*attack, dt);
        }
    }
    for (const GameplayCommand& command : commands)
    {
        if (const auto* build = std::get_if<BuildCommand>(&command))
        {
            execute(*build);
        }
    }
    for (const GameplayCommand& command : commands)
    {
        if (const auto* move = std::get_if<MoveCommand>(&command))
        {
            execute(*move, dt);
        }
    }
    for (const GameplayCommand& command : commands)
    {
        if (const auto* knockback =
                std::get_if<KnockbackCommand>(&command))
        {
            execute(*knockback, dt);
        }
    }
}

void GameplayCommandProcessor::execute(
    const MoveCommand& command,
    float dt) const
{
    if (!command.actor)
    {
        return;
    }
    if (!command.actor->canAcceptMovementInput())
    {
        command.actor->setVelocity({});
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

void GameplayCommandProcessor::execute(
    const AttackCommand& command,
    float) const
{
    if (command.actor)
    {
        if (command.actor->tryStartAttack(command.direction))
        {
            m_attackResolver.resolve(*command.actor);
        }
    }
}

void GameplayCommandProcessor::execute(
    const KnockbackCommand& command,
    float dt) const
{
    if (!command.actor || !command.actor->hasKnockback() || dt <= 0.0f)
    {
        return;
    }

    const sf::Vector2f displacement =
        command.actor->nextKnockbackDisplacement(dt);
    if (displacement.x != 0.0f || displacement.y != 0.0f)
    {
        (void)m_movementResolver.move(
            *command.actor,
            displacement / dt,
            dt);
    }
    command.actor->advanceKnockback(dt);
}

void GameplayCommandProcessor::execute(const BuildCommand& command) const
{
    if (!command.builder)
    {
        return;
    }

    for (const EntityRegistry::Record& record : m_entities.records())
    {
        if (!record.entity || record.entity.get() == command.builder)
        {
            continue;
        }

        const std::optional<BuildingComponent>& building =
            record.entity->getBuilding();
        if (!building || building->isConstructed())
        {
            continue;
        }

        const sf::FloatRect worldFootprint{
            record.entity->getPosition() + building->footprint().position,
            building->footprint().size,
        };
        const float allowedDistance = building->interactionDistance();
        if (squaredDistanceToRect(
                command.builder->getPosition(),
                worldFootprint) <= allowedDistance * allowedDistance)
        {
            record.entity->completeConstruction();
            std::cout << "[Building] Constructed "
                      << record.instanceId << "\n";
        }
    }
}

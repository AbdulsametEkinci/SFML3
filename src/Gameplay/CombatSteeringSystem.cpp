#include "CombatSteeringSystem.hpp"

#include "../Entity/SteeringRequestComponent.hpp"
#include "../Entity/SteeringStateComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"

#include <algorithm>
#include <cmath>

namespace Gameplay
{
namespace
{
constexpr float directionDeadZoneCosine = 0.998629535f; // 3 degrees

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

float length(sf::Vector2f value)
{
    return std::sqrt(lengthSquared(value));
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float magnitude = length(value);
    return magnitude > 0.001f ? value / magnitude : sf::Vector2f{};
}

float dot(sf::Vector2f first, sf::Vector2f second)
{
    return first.x * second.x + first.y * second.y;
}

sf::Vector2f stableDirection(
    const SteeringRequestComponent& request,
    SteeringStateComponent& state)
{
    const float requestedMagnitude =
        std::clamp(length(request.direction), 0.0f, 1.0f);
    if (requestedMagnitude <= 0.001f)
    {
        state = SteeringStateComponent{};
        return {};
    }

    const sf::Vector2f requested = normalized(request.direction);
    if (!state.hasStableDirection ||
        dot(state.stableDirection, requested) < directionDeadZoneCosine)
    {
        state.stableDirection = requested;
        state.hasStableDirection = true;
    }
    return state.stableDirection * requestedMagnitude;
}
}

void CombatSteeringSystem::resolve(
    World::GameWorld& world,
    float,
    IntentBuffer& outIntents) const
{
    ComponentRegistry& components = world.components();
    components.each<
        SteeringRequestComponent,
        SteeringStateComponent,
        UnitOrderComponent>(
        [&](EntityId actor,
            SteeringRequestComponent& request,
            SteeringStateComponent& state,
            const UnitOrderComponent& order)
        {
        if (!request.active || request.ownerOrderId != order.orderId)
        {
            state = SteeringStateComponent{};
            outIntents.emplace_back(
                MoveIntent{
                    actor,
                    {},
                    1.0f,
                    MoveIntentAuthority::CombatOrder,
                });
            return;
        }
        outIntents.emplace_back(
            MoveIntent{
                actor,
                stableDirection(request, state),
                request.speedMultiplier,
                MoveIntentAuthority::CombatOrder,
            });
        });
}
}

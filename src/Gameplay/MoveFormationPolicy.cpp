#include "MoveFormationPolicy.hpp"

#include "../Entity/TransformComponent.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace Gameplay
{
namespace
{
constexpr float preferredSpacing = 52.0f;
constexpr float maximumRoleWidth = 520.0f;
constexpr float lancerForwardOffset = 72.0f;
constexpr float archerRearOffset = -72.0f;

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

sf::Vector2f normalizedOrDefault(sf::Vector2f value)
{
    const float squared = lengthSquared(value);
    if (squared <= 0.001f)
    {
        return {0.0f, 1.0f};
    }
    return value / std::sqrt(squared);
}

float roleOffset(EntityKind kind)
{
    if (kind == EntityKind::Lancer)
    {
        return lancerForwardOffset;
    }
    if (kind == EntityKind::Archer)
    {
        return archerRearOffset;
    }
    return 0.0f;
}
}

std::vector<MoveFormationAssignment> MoveFormationPolicy::assign(
    const std::vector<EntityId>& actors,
    sf::Vector2f destination,
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    std::vector<MoveFormationAssignment> result;
    if (actors.empty())
    {
        return result;
    }

    sf::Vector2f centroid;
    std::size_t positionedCount = 0;
    for (EntityId actor : actors)
    {
        if (const TransformComponent* transform =
                components.getTransform(actor))
        {
            centroid += transform->position;
            ++positionedCount;
        }
    }
    if (positionedCount == 0)
    {
        return result;
    }
    centroid /= static_cast<float>(positionedCount);

    const sf::Vector2f forward =
        normalizedOrDefault(destination - centroid);
    const sf::Vector2f lateral{-forward.y, forward.x};
    constexpr std::array<EntityKind, 3> roleOrder{
        EntityKind::Lancer,
        EntityKind::Warrior,
        EntityKind::Archer,
    };

    result.reserve(actors.size());
    for (EntityKind role : roleOrder)
    {
        std::vector<EntityId> members;
        for (EntityId actor : actors)
        {
            if (entities.kind(actor) == role)
            {
                members.push_back(actor);
            }
        }
        std::sort(
            members.begin(),
            members.end(),
            [](EntityId left, EntityId right)
            {
                return left.value < right.value;
            });
        if (members.empty())
        {
            continue;
        }

        const float spacing = members.size() <= 1
            ? 0.0f
            : std::min(
                  preferredSpacing,
                  maximumRoleWidth /
                      static_cast<float>(members.size() - 1));
        const float centerIndex =
            static_cast<float>(members.size() - 1) * 0.5f;
        for (std::size_t index = 0; index < members.size(); ++index)
        {
            const float lateralOffset =
                (static_cast<float>(index) - centerIndex) * spacing;
            result.push_back({
                members[index],
                destination + forward * roleOffset(role) +
                    lateral * lateralOffset,
            });
        }
    }
    return result;
}
}

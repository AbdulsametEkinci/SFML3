#include "WarriorChaseSystem.hpp"

#include "CombatProfileCatalog.hpp"
#include "../Entity/AttackComponent.hpp"

#include <cmath>

namespace
{
sf::Vector2f pointingToward(
    const sf::Vector2f& from,
    const sf::Vector2f& to)
{
    const sf::Vector2f delta = to - from;
    const float length = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    return length > 0.0f ? delta / length : delta;
}

// Agree with the Warrior's authored attack area instead of guessing: reach is
// the farthest point of the attack sector from the actor's pivot (opposite
// radial + offset). The attack only starts once the Hero is inside this.
float warriorAttackReach()
{
    const AttackProfile* profile =
        Gameplay::combatProfile(EntityKind::Warrior);
    if (!profile)
    {
        return 90.0f;
    }
    const float offset = std::hypot(
        profile->area.localCenter.x,
        profile->area.localCenter.y);
    return offset +
           std::max(profile->area.radii.x, profile->area.radii.y);
}
}

namespace Gameplay
{
void WarriorChaseSystem::collect(
    const World::GameWorld& world,
    const ControlAssignments& controls,
    IntentBuffer& outIntents) const
{
    const EntityRegistry& entities = world.entities();
    const ComponentRegistry& components = world.components();

    const EntityId hero = controls.entity(ControlSlot::Primary);
    if (!hero || !entities.contains(hero))
    {
        return;
    }
    const TransformComponent* heroTransform =
        components.getTransform(hero);
    if (!heroTransform)
    {
        return;
    }

    const float attackReach = warriorAttackReach();
    for (const EntityId& id : entities.ids())
    {
        if (entities.kind(id) != EntityKind::Warrior ||
            controls.contains(id))
        {
            continue;
        }
        const TransformComponent* transform =
            components.getTransform(id);
        if (!transform)
        {
            continue;
        }

        // Straight (no pathfinding): walk the raw Hero-hand direction.
        const sf::Vector2f heroDirection =
            pointingToward(transform->position, heroTransform->position);
        const float distance = std::hypot(
            heroTransform->position.x - transform->position.x,
            heroTransform->position.y - transform->position.y);
        if (distance > kAggroRadius)
        {
            continue;
        }

        outIntents.emplace_back(
            MoveIntent{id, heroDirection});
        // Attack only once the Hero is actually inside the attack area, so
        // the warrior walks up to the Hero first (movement is locked during
        // an attack) instead of swinging at empty range and never closing in.
        if (distance <= attackReach)
        {
            outIntents.emplace_back(
                AttackIntent{id, hero, heroDirection});
        }
    }
}
}
#pragma once

// TEMPORARY hardcoded test command (single file, meant to be deleted later).
// When the Hero stands inside the Castle interaction area and presses the
// "F" key (the former DebugUnit attack input, now free), spend -10 wood and
// -30 meat and spawn a Lancer next to the Hero. Spawned Lancers follow the
// Hero and attack the nearest Warrior.

#include "CombatProfileCatalog.hpp"
#include "ControlAssignments.hpp"
#include "GameplayIntent.hpp"
#include "ResourceStockpile.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../World/GameWorld.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Gameplay
{
class HardcodedCastleLancerCommand
{
public:
    void collect(
        World::GameWorld& world,
        const Input::InputSnapshot& input,
        const ControlAssignments& controls,
        ResourceStockpile& resources,
        float dt,
        IntentBuffer& outIntents)
    {
        const EntityRegistry& entities = world.entities();
        const ComponentRegistry& components = world.components();

        const EntityId hero = controls.entity(ControlSlot::Primary);
        const EntityId castle = entities.findFirstId(EntityKind::Castle);
        if (!hero || !castle)
        {
            return;
        }
        const TransformComponent* heroTransform =
            components.getTransform(hero);
        const TransformComponent* castleTransform =
            components.getTransform(castle);
        if (!heroTransform || !castleTransform)
        {
            return;
        }

        const float distanceToCastle = std::hypot(
            heroTransform->position.x - castleTransform->position.x,
            heroTransform->position.y - castleTransform->position.y);

        const bool canAfford =
            resources.amount(ResourceKind::Wood) >= kWoodCost &&
            resources.amount(ResourceKind::Meat) >= kMeatCost;
        if (input.debugUnitAttackPressed &&
            distanceToCastle <= kCastleInteractionRadius &&
            canAfford)
        {
            (void)resources.trySpend(ResourceKind::Wood, kWoodCost);
            (void)resources.trySpend(ResourceKind::Meat, kMeatCost);
            const LevelComponent* level = components.getLevel(hero);
            const EntityId lancer = world.spawn(
                EntityKind::Lancer,
                heroTransform->position + sf::Vector2f{0.0f, 96.0f},
                level ? level->current : 0);
            if (lancer)
            {
                m_lancers.push_back(lancer);
            }
        }

        const float attackReach = lancerAttackReach();
        for (const EntityId& lancerId : m_lancers)
        {
            if (!entities.contains(lancerId))
            {
                continue;
            }
            const TransformComponent* lancerTransform =
                components.getTransform(lancerId);
            if (!lancerTransform)
            {
                continue;
            }

            const sf::Vector2f toHero =
                heroTransform->position - lancerTransform->position;
            const float distanceToHero = std::hypot(toHero.x, toHero.y);

            // Follow the Hero but stop at a 64px personal space: never walk
            // closer than that, just hold position at the ring edge.
            if (distanceToHero > kFollowRadius)
            {
                outIntents.emplace_back(
                    MoveIntent{lancerId, toHero / distanceToHero});
            }

            // Per-lancer 2 second cooldown between attacks.
            float& cooldown = m_attackCooldowns[lancerId.value];
            cooldown = std::max(cooldown - dt, 0.0f);

            std::optional<EntityId> nearestWarrior;
            for (const EntityId& id : entities.ids())
            {
                if (entities.kind(id) != EntityKind::Warrior ||
                    id == lancerId)
                {
                    continue;
                }
                const TransformComponent* warriorTransform =
                    components.getTransform(id);
                if (!warriorTransform)
                {
                    continue;
                }
                const float distance = std::hypot(
                    warriorTransform->position.x - lancerTransform->position.x,
                    warriorTransform->position.y - lancerTransform->position.y);
                if (distance <= attackReach)
                {
                    nearestWarrior = id;
                    break;
                }
            }
            if (nearestWarrior && cooldown <= 0.0f)
            {
                cooldown = kAttackDelay;
                outIntents.emplace_back(
                    AttackIntent{
                        lancerId,
                        *nearestWarrior,
                        pointingToward(
                            lancerTransform->position,
                            components.getTransform(*nearestWarrior)->position),
                    });
            }
        }
    }

private:
    static constexpr int kWoodCost = 10;
    static constexpr int kMeatCost = 30;
    static constexpr float kCastleInteractionRadius = 300.0f;
    // Lancers keep this distance around the Hero (they do not walk closer).
    static constexpr float kFollowRadius = 200.0f;
    // Delay between two attacks of the same Lancer.
    static constexpr float kAttackDelay = 2.0f;

    static float lancerAttackReach()
    {
        const AttackProfile* profile =
            Gameplay::combatProfile(EntityKind::Lancer);
        if (!profile)
        {
            return 144.0f;
        }
        const float offset = std::hypot(
            profile->area.localCenter.x,
            profile->area.localCenter.y);
        return offset +
               std::max(profile->area.radii.x, profile->area.radii.y);
    }

    static sf::Vector2f pointingToward(
        const sf::Vector2f& from,
        const sf::Vector2f& to)
    {
        const sf::Vector2f delta = to - from;
        const float length = std::sqrt(
            delta.x * delta.x + delta.y * delta.y);
        return length > 0.0f ? delta / length : delta;
    }

    std::vector<EntityId> m_lancers;
    std::unordered_map<std::uint32_t, float> m_attackCooldowns;
};
}
#include "PlayerIntentSystem.hpp"

namespace
{
std::optional<sf::Vector2f> directionIntent(sf::Vector2f input)
{
    return input.x != 0.0f || input.y != 0.0f
               ? std::optional<sf::Vector2f>{input}
               : std::nullopt;
}
}

namespace Gameplay
{
void PlayerIntentSystem::collect(
    const Input::InputSnapshot& input,
    const ControlAssignments& controls,
    IntentBuffer& outIntents) const
{
    const EntityId primary = controls.entity(ControlSlot::Primary);
    if (primary)
    {
        outIntents.emplace_back(
            MoveIntent{
                primary,
                input.primaryMovement,
                1.0f,
                MoveIntentAuthority::PlayerControl,
            });
        if (input.primaryAttackPressed)
        {
            outIntents.emplace_back(
                AttackIntent{
                    primary,
                    std::nullopt,
                    directionIntent(input.primaryMovement),
                });
        }
        outIntents.emplace_back(
            SetDefenceIntent{
                primary,
                input.primaryDefenceHeld,
                directionIntent(input.primaryMovement),
            });
        if (input.primaryInteractPressed)
        {
            outIntents.emplace_back(InteractIntent{primary});
        }
        if (input.primaryLevelOverride)
        {
            outIntents.emplace_back(
                LevelOverrideIntent{
                    primary,
                    *input.primaryLevelOverride,
                });
        }
    }

    const EntityId debugUnit =
        controls.entity(ControlSlot::DebugUnit);
    if (debugUnit)
    {
        outIntents.emplace_back(
            MoveIntent{
                debugUnit,
                input.debugUnitMovement,
                1.0f,
                MoveIntentAuthority::PlayerControl,
            });
        if (input.debugUnitAttackPressed)
        {
            outIntents.emplace_back(
                AttackIntent{
                    debugUnit,
                    std::nullopt,
                    directionIntent(input.debugUnitMovement),
                });
        }
    }

    const EntityId archer =
        controls.entity(ControlSlot::ArcherPreview);
    if (archer)
    {
        outIntents.emplace_back(
            MoveIntent{
                archer,
                input.archerMovement,
                1.0f,
                MoveIntentAuthority::PlayerControl,
            });
        if (input.archerAttackPressed)
        {
            outIntents.emplace_back(
                AttackIntent{
                    archer,
                    std::nullopt,
                    directionIntent(input.archerMovement),
                });
        }
    }
}
}

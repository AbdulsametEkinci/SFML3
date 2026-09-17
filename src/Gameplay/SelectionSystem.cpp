#include "SelectionSystem.hpp"

#include "../Entity/CombatAiComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/GarrisonComponent.hpp"
#include "../Entity/HealthComponent.hpp"

#include <algorithm>

namespace Gameplay
{
namespace
{
bool selectableArmyUnit(
    EntityId entity,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    PlayerColor faction)
{
    const HealthComponent* health = components.getHealth(entity);
    const FactionComponent* owner = components.getFaction(entity);
    return entities.contains(entity) &&
           isArmyUnitKind(entities.kind(entity)) &&
           components.getCombatAi(entity) &&
           !components.getGarrisoned(entity) &&
           owner && owner->color == faction &&
           health && !health->depleted();
}

void synchronizePrimary(SelectionState& selection)
{
    if (selection.selectedEntities.empty())
    {
        selection.selectedEntity = {};
        return;
    }
    if (std::find(
            selection.selectedEntities.begin(),
            selection.selectedEntities.end(),
            selection.selectedEntity) == selection.selectedEntities.end())
    {
        selection.selectedEntity = selection.selectedEntities.back();
    }
}
}

void SelectionSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    SelectionState& selection) const
{
    selection.selectedEntities.erase(
        std::remove_if(
            selection.selectedEntities.begin(),
            selection.selectedEntities.end(),
            [&](EntityId entity)
            {
                const HealthComponent* health = components.getHealth(entity);
                return !entities.contains(entity) ||
                       (health && health->depleted());
            }),
        selection.selectedEntities.end());
    synchronizePrimary(selection);

    for (const Intent& intent : intents)
    {
        if (const auto* select = std::get_if<SelectEntityIntent>(&intent))
        {
            if (entities.contains(select->entity) &&
                components.getPawn(select->entity))
            {
                selection.selectSingle(select->entity, true);
            }
            else
            {
                selection.clear();
            }
            continue;
        }

        const auto* army = std::get_if<SelectArmyUnitsIntent>(&intent);
        if (!army || !selectableArmyUnit(
                army->exemplar,
                entities,
                components,
                PlayerColor::Blue))
        {
            continue;
        }

        // Pawn and army selections are separate interaction contexts. An army
        // gesture always closes the Pawn tools even when Shift is held.
        if (selection.selectedEntity &&
            components.getPawn(selection.selectedEntity))
        {
            selection.clear();
        }
        selection.pawnToolPaletteOpen = false;

        const bool selectKind =
            army->operation == ArmySelectionOperation::ReplaceKind ||
            army->operation == ArmySelectionOperation::AddKind;
        const bool replace =
            army->operation == ArmySelectionOperation::Replace ||
            army->operation == ArmySelectionOperation::ReplaceKind;
        if (replace)
        {
            selection.selectedEntities.clear();
            selection.selectedEntity = {};
        }

        if (selectKind)
        {
            const EntityKind kind = entities.kind(army->exemplar);
            for (EntityId candidate : entities.ids())
            {
                if (entities.kind(candidate) == kind &&
                    selectableArmyUnit(
                        candidate,
                        entities,
                        components,
                        PlayerColor::Blue) &&
                    !selection.contains(candidate))
                {
                    selection.selectedEntities.push_back(candidate);
                }
            }
        }
        else if (army->operation == ArmySelectionOperation::Toggle &&
                 selection.contains(army->exemplar))
        {
            selection.selectedEntities.erase(
                std::remove(
                    selection.selectedEntities.begin(),
                    selection.selectedEntities.end(),
                    army->exemplar),
                selection.selectedEntities.end());
        }
        else if (!selection.contains(army->exemplar))
        {
            selection.selectedEntities.push_back(army->exemplar);
        }

        selection.selectedEntity = army->exemplar;
        synchronizePrimary(selection);
    }
}
}

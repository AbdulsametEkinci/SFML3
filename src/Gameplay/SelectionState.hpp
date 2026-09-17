#pragma once

#include "../World/EntityId.hpp"

#include <algorithm>
#include <vector>

struct SelectionState
{
    // Primary is retained for the existing single-Pawn tool flow. The vector
    // is authoritative for army commands and may contain mixed combat roles.
    EntityId selectedEntity;
    std::vector<EntityId> selectedEntities;
    bool pawnToolPaletteOpen = false;

    [[nodiscard]] bool contains(EntityId entity) const
    {
        return std::find(
                   selectedEntities.begin(),
                   selectedEntities.end(),
                   entity) != selectedEntities.end() ||
               (selectedEntities.empty() && selectedEntity == entity);
    }

    void clear()
    {
        selectedEntity = {};
        selectedEntities.clear();
        pawnToolPaletteOpen = false;
    }

    void selectSingle(EntityId entity, bool showPawnTools)
    {
        selectedEntity = entity;
        selectedEntities.clear();
        if (entity)
        {
            selectedEntities.push_back(entity);
        }
        pawnToolPaletteOpen = showPawnTools;
    }
};

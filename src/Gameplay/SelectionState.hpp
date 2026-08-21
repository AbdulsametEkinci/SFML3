#pragma once

#include "../World/EntityId.hpp"

struct SelectionState
{
    EntityId selectedEntity;
    bool pawnToolPaletteOpen = false;
};

#pragma once

#include "GameplayEvent.hpp"
#include "LevelFlowDefinition.hpp"

namespace Gameplay
{
class LevelFlowSystem
{
public:
    void apply(
        const LevelFlowDefinition& definition,
        LevelProgressState& progress,
        ResourceStockpile& resources,
        GameplayEventBuffer& events) const;
};
}

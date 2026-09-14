#pragma once

#include "ResourceStockpile.hpp"
#include "../World/EntityId.hpp"

#include <string>
#include <unordered_set>
#include <vector>

namespace Gameplay
{
enum class LevelEffectKind
{
    GrantResource,
    SetFlag,
    UnlockRegion,
};

struct LevelEffectDefinition
{
    LevelEffectKind kind = LevelEffectKind::SetFlag;
    ResourceKind resource = ResourceKind::Wood;
    int amount = 0;
    std::string key;
};

struct DialogueCompletionRule
{
    std::string id;
    EntityId speaker;
    bool once = true;
    std::vector<LevelEffectDefinition> effects;
};

struct LevelFlowDefinition
{
    std::string levelId;
    std::vector<DialogueCompletionRule> dialogueCompleted;
};

struct LevelProgressState
{
    std::unordered_set<std::string> completedRules;
    std::unordered_set<std::string> flags;
    std::unordered_set<std::string> unlockedRegions;

    [[nodiscard]] bool hasFlag(const std::string& id) const
    {
        return flags.find(id) != flags.end();
    }
};
}

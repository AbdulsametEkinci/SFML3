#pragma once

#include "../Gameplay/LevelFlowDefinition.hpp"
#include "../Map/AuthoredWorldDto.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace Content
{
struct AuthoredDialogueCompletionRule
{
    std::string id;
    std::string speakerSourceId;
    bool once = true;
    std::vector<Gameplay::LevelEffectDefinition> effects;
};

struct AuthoredLevelFlowDefinition
{
    std::string levelId;
    std::vector<AuthoredDialogueCompletionRule> dialogueCompleted;
};

class LevelCatalogLoader
{
public:
    [[nodiscard]] bool load(
        const std::filesystem::path& projectRoot,
        const std::string& levelId,
        AuthoredLevelFlowDefinition& outDefinition,
        std::string& outError) const;
};

[[nodiscard]] bool resolveLevelFlow(
    const AuthoredLevelFlowDefinition& authoredFlow,
    const AuthoredWorldDto& authoredWorld,
    Gameplay::LevelFlowDefinition& outDefinition,
    std::string& outError);
}

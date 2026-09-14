#include "LevelCatalog.hpp"

#include "../Utility/SimpleJson.hpp"

#include <algorithm>
#include <optional>
#include <unordered_set>
#include <utility>

namespace
{
bool fail(std::string& error, const std::string& message)
{
    error = "[LevelCatalog] " + message;
    return false;
}

std::optional<ResourceKind> resourceKind(const std::string& value)
{
    if (value == "Wood") return ResourceKind::Wood;
    if (value == "Meat") return ResourceKind::Meat;
    if (value == "Gold") return ResourceKind::Gold;
    return std::nullopt;
}
}

namespace Content
{
bool LevelCatalogLoader::load(
    const std::filesystem::path& projectRoot,
    const std::string& levelId,
    AuthoredLevelFlowDefinition& outDefinition,
    std::string& outError) const
{
    outDefinition = {};
    outDefinition.levelId = levelId;
    outError.clear();
    SimpleJson::Value root;
    const std::filesystem::path path =
        projectRoot / "Assets/Data/levels" /
        (levelId + ".json");
    if (!SimpleJson::parseFile(path, root, outError))
    {
        outError = "[LevelCatalog] " + outError;
        return false;
    }
    if (!root.isObject() || root.get("schemaVersion").asInt() != 1)
    {
        return fail(outError, "unsupported or missing schemaVersion");
    }
    const std::string authoredLevelId =
        root.get("levelId").asStringOr("");
    if (authoredLevelId != levelId)
    {
        return fail(
            outError,
            "levelId does not match file name " + levelId);
    }

    const SimpleJson::Value& completionRules =
        root.get("onDialogueCompleted");
    if (!completionRules.isArray())
    {
        return fail(outError, "onDialogueCompleted must be an array");
    }

    std::unordered_set<std::string> ruleIds;

    for (const SimpleJson::Value& item :
         completionRules.asArray())
    {
        AuthoredDialogueCompletionRule rule;
        rule.id = item.get("id").asStringOr("");
        rule.speakerSourceId =
            item.get("speakerSourceId").asStringOr("");
        rule.once = item.get("once").asBool(true);
        if (rule.id.empty() || rule.speakerSourceId.empty())
        {
            return fail(
                outError,
                "dialogue completion rule requires id and speakerSourceId");
        }
        if (!ruleIds.insert(rule.id).second)
        {
            return fail(outError, "duplicate dialogue rule id " + rule.id);
        }
        const SimpleJson::Value& effects = item.get("effects");
        if (!effects.isArray() || effects.asArray().empty())
        {
            return fail(
                outError,
                "dialogue rule " + rule.id +
                    " requires at least one effect");
        }
        for (const SimpleJson::Value& authoredEffect :
             effects.asArray())
        {
            Gameplay::LevelEffectDefinition effect;
            const std::string type =
                authoredEffect.get("type").asStringOr("");
            if (type == "grant_resource")
            {
                const auto resource = resourceKind(
                    authoredEffect.get("resource").asStringOr(""));
                if (!resource)
                {
                    return fail(outError, "grant_resource has invalid resource");
                }
                effect.kind = Gameplay::LevelEffectKind::GrantResource;
                effect.resource = *resource;
                effect.amount = authoredEffect.get("amount").asInt();
                if (effect.amount <= 0)
                {
                    return fail(
                        outError,
                        "grant_resource amount must be positive");
                }
            }
            else if (type == "set_flag")
            {
                effect.kind = Gameplay::LevelEffectKind::SetFlag;
                effect.key = authoredEffect.get("flag").asStringOr("");
            }
            else if (type == "unlock_region")
            {
                effect.kind = Gameplay::LevelEffectKind::UnlockRegion;
                effect.key = authoredEffect.get("region").asStringOr("");
            }
            else
            {
                return fail(outError, "unknown level effect " + type);
            }
            if (effect.kind != Gameplay::LevelEffectKind::GrantResource &&
                effect.key.empty())
            {
                return fail(outError, "level effect requires a non-empty key");
            }
            rule.effects.push_back(std::move(effect));
        }
        outDefinition.dialogueCompleted.push_back(std::move(rule));
    }
    return true;
}

bool resolveLevelFlow(
    const AuthoredLevelFlowDefinition& authoredFlow,
    const AuthoredWorldDto& authoredWorld,
    Gameplay::LevelFlowDefinition& outDefinition,
    std::string& outError)
{
    outDefinition = {};
    outDefinition.levelId = authoredFlow.levelId;
    for (const AuthoredDialogueCompletionRule& authoredRule :
         authoredFlow.dialogueCompleted)
    {
        const auto speaker = std::find_if(
            authoredWorld.entities.begin(),
            authoredWorld.entities.end(),
            [&authoredRule](const AuthoredEntityDto& entity)
            {
                return entity.sourceInstanceId ==
                       authoredRule.speakerSourceId;
            });
        if (speaker == authoredWorld.entities.end() ||
            !speaker->spawn.id)
        {
            return fail(
                outError,
                "rule " + authoredRule.id +
                    " references missing LDtk speaker " +
                    authoredRule.speakerSourceId);
        }
        outDefinition.dialogueCompleted.push_back({
            authoredRule.id,
            speaker->spawn.id,
            authoredRule.once,
            authoredRule.effects,
        });
    }
    return true;
}
}

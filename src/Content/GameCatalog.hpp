#pragma once

#include "../Entity/EntityAssemblyProfile.hpp"
#include "../Gameplay/ResourceProfileCatalog.hpp"
#include "../Presentation/HitReactionCatalog.hpp"
#include "../Rendering/DustEffectCatalog.hpp"
#include "../Rendering/EntityVisualCatalog.hpp"
#include "../Rendering/FactionVisualCatalog.hpp"
#include "../Rendering/ResourceVisualCatalog.hpp"
#include "../UI/EntityUiProfile.hpp"

#include <array>
#include <optional>
#include <vector>

namespace Content
{
struct EntityDefinition
{
    EntityAssemblyProfile assembly;
    Rendering::EntityVisualDefinition visual;
    UI::EntityUiProfile ui;
    std::optional<Rendering::DepletedResourceVisualDefinition>
        depletedVisual;
    std::optional<Presentation::HitReactionStyle> hitReaction;
};

struct RenderEffectCatalog
{
    Rendering::DustEffectDefinition mainDust;
    Rendering::DustEffectDefinition overlayDust;
    Rendering::AlternateAnimationAsset arrow;
    float deathEffectDuration = 1.0f;
    float dyingUnitFadeTime = 0.6f;
    sf::Vector2f dustOverlayOffset{16.0f, 16.0f};
};

class GameCatalog
{
public:
    GameCatalog();

    [[nodiscard]] EntityDefinition& entity(EntityKind kind);
    [[nodiscard]] const EntityDefinition& entity(EntityKind kind) const;
    [[nodiscard]] std::vector<EntityAssemblyProfile>
    assemblyProfiles() const;

    Gameplay::ResourceWorkCatalog resourceWork;
    std::vector<Rendering::FactionTexturePathRule> factionTextureRules;
    RenderEffectCatalog effects;

private:
    static constexpr std::size_t entityKindCount =
        static_cast<std::size_t>(EntityKind::Count);
    std::array<EntityDefinition, entityKindCount> m_entities;
};
}

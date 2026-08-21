#pragma once

#include "Layout.hpp"
#include "UiSkinRegistry.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/BuildingArchetype.hpp"
#include "../Entity/PawnComponent.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <array>
#include <optional>
#include <vector>

namespace UI
{
struct WorldThreeSliceElementProfile
{
    SkinId skin = SkinId::BigBarBase;
    LayoutTransform layoutFromEntityPivot;
    std::size_t centerRepeatCount = 1;
};

struct WorldProgressBarElementProfile
{
    SkinId baseSkin = SkinId::BigBarBase;
    SkinId fillSkin = SkinId::BigBarFill;
    LayoutTransform layoutFromEntityPivot;
    std::size_t baseCenterRepeatCount = 1;
    sf::Vector2f fillOffset;
    float maximumFillWidth = 0.0f;
};

struct WorldPlacementCursorElementProfile
{
    SkinId skin = SkinId::Cursor04;
    std::array<sf::Vector2f, 4> anchorsFromEntityPivot;
};

struct PawnBuildingChoiceProfile
{
    BuildingArchetype archetype = BuildingArchetype::House;
    const char* label = "";
    sf::FloatRect clickableBoundsFromEntityPivot;
};

struct PawnBuildingMenuProfile
{
    std::array<PawnBuildingChoiceProfile, 3> choices;
};

struct PawnToolSlotProfile
{
    SkinId skin = SkinId::Tool01;
    PawnJob job = PawnJob::Unassigned;
    sf::Vector2f spriteOffsetFromEntityPivot;
    sf::FloatRect clickableBoundsFromEntityPivot;
};

struct PawnToolPaletteProfile
{
    sf::FloatRect selectionBoundsFromEntityPivot;
    std::array<PawnToolSlotProfile, 4> slots;
};

struct EntityUiProfile
{
    std::vector<WorldThreeSliceElementProfile> threeSliceElements;
    std::vector<WorldProgressBarElementProfile> progressBarElements;
    std::optional<WorldPlacementCursorElementProfile> placementCursor;
    std::optional<PawnToolPaletteProfile> pawnToolPalette;
    std::optional<PawnBuildingMenuProfile> pawnBuildingMenu;
};

[[nodiscard]] const EntityUiProfile& entityUiProfile(EntityKind kind);
}

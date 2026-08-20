#pragma once

#include "Layout.hpp"
#include "UiSkinRegistry.hpp"
#include "../Entity/EntityKind.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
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
};

struct EntityUiProfile
{
    std::vector<WorldThreeSliceElementProfile> threeSliceElements;
    std::vector<WorldProgressBarElementProfile> progressBarElements;
    std::optional<WorldPlacementCursorElementProfile> placementCursor;
};

[[nodiscard]] const EntityUiProfile& entityUiProfile(EntityKind kind);
}

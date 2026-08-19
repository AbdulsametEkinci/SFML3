#pragma once

#include "HorizontalThreeSlice.hpp"
#include "ProgressBar.hpp"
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
    sf::Vector2f anchorOffsetFromEntityPivot;
    sf::Vector2f widgetPivot{0.5f, 0.5f};
    std::size_t centerRepeatCount = 1;
    float scale = 1.0f;
};

struct WorldProgressBarElementProfile
{
    SkinId baseSkin = SkinId::BigBarBase;
    SkinId fillSkin = SkinId::BigBarFill;
    sf::Vector2f anchorOffsetFromEntityPivot;
    sf::Vector2f widgetPivot{0.5f, 0.5f};
    std::size_t baseCenterRepeatCount = 1;
    float scale = 1.0f;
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

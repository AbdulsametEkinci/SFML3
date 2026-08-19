#pragma once

#include "HorizontalThreeSlice.hpp"
#include "ProgressBar.hpp"
#include "../Entity/EntityKind.hpp"

#include <SFML/System/Vector2.hpp>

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
    float visibleFillWidth = 0.0f;
};

struct EntityUiProfile
{
    std::vector<WorldThreeSliceElementProfile> threeSliceElements;
    std::vector<WorldProgressBarElementProfile> progressBarElements;
};

[[nodiscard]] const EntityUiProfile& entityUiProfile(EntityKind kind);
}

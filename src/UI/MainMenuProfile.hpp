#pragma once

#include "HorizontalThreeSlice.hpp"
#include "NineSlice.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <array>

namespace UI
{
struct MainMenuUtilityButtonProfile
{
    SkinId slotSkin = SkinId::BannerSlot;
    SkinId iconSkin = SkinId::Icon09;
    LayoutTransform layout;
    bool enabled = true;
};

struct MainMenuProfile
{
    NineSliceWidget background;
    HorizontalThreeSliceWidget headerRibbon;
    std::array<HorizontalThreeSliceWidget, 2> swordRows;
    TextWidget headerText;
    TextWidget playText;
    LayoutBox playHitArea;
    MainMenuUtilityButtonProfile closeButton;
    MainMenuUtilityButtonProfile musicButton;
};

[[nodiscard]] const MainMenuProfile& mainMenuProfile();
}

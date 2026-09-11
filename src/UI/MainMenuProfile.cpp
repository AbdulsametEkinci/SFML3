#include "MainMenuProfile.hpp"

namespace UI
{
const MainMenuProfile& mainMenuProfile()
{
    // Measurements were copied from an LDtk menu mockup. Runtime never loads
    // that reference level; this profile owns the actual UI composition.
    static const MainMenuProfile profile{
        {
            SkinId::SpecialPaper,
            {{960.0f, 532.0f}, {0.5f, 0.5f}, 1.0f},
            18,
            9,
        },
        {
            SkinId::BigRibbonBlue,
            {{960.0f, 372.0f}, {0.5f, 0.5f}, 1.0f},
            6,
        },
        {
            HorizontalThreeSliceWidget{
                SkinId::SwordBlue,
                {{960.0f, 564.0f}, {0.5f, 0.5f}, 1.0f},
                2,
            },
            HorizontalThreeSliceWidget{
                SkinId::SwordRed,
                {{960.0f, 692.0f}, {0.5f, 0.5f}, 1.0f},
                2,
            },
        },
        {
            "Ceng Master 3000",
            {
                {{960.0f, 372.0f}, {0.5f, 0.5f}, 1.0f},
                {256.0f, 64.0f},
            },
            {
                42,
                sf::Color(244, 226, 178),
                sf::Color(31, 38, 58),
                2.0f,
            },
            {8.0f, 6.0f},
        },
        {
            "Play",
            {
                {{976.0f, 564.0f}, {0.5f, 0.5f}, 1.0f},
                {128.0f, 64.0f},
            },
            {
                40,
                sf::Color(54, 45, 43),
                sf::Color(236, 211, 153),
                1.0f,
            },
            {8.0f, 6.0f},
        },
        {
            {{976.0f, 564.0f}, {0.5f, 0.5f}, 1.0f},
            {128.0f, 64.0f},
        },
        {
            SkinId::BannerSlot,
            SkinId::Icon09,
            {{1824.0f, 96.0f}, {0.5f, 0.5f}, 1.0f},
            true,
        },
        {
            SkinId::BannerSlot,
            SkinId::Icon12,
            {{1824.0f, 160.0f}, {0.5f, 0.5f}, 1.0f},
            false,
        },
    };
    return profile;
}
}

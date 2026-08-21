#include "ResourceHudProfile.hpp"

#include <utility>

namespace UI
{
namespace
{
constexpr float threeQuarter = 3.0f / 4.0f;
constexpr float scaledPatchSize = 64.0f * threeQuarter;

SpriteWidget sprite(
    SkinId skin,
    sf::Vector2f anchor)
{
    return {
        skin,
        {anchor, {0.5f, 0.5f}, threeQuarter},
        sf::Color::White,
    };
}

ResourceCounterProfile counter(
    SkinId iconSkin,
    std::size_t row,
    std::optional<Rendering::AnimationClipVisual> animation = std::nullopt)
{
    const float centerY =
        scaledPatchSize * (static_cast<float>(row) + 0.5f);
    const sf::Vector2f paperCenter{
        scaledPatchSize * 0.5f,
        centerY,
    };
    const sf::Vector2f bannerMidCenter{
        scaledPatchSize * 1.5f,
        centerY,
    };
    const sf::Vector2f bannerRightCenter{
        scaledPatchSize * 2.5f,
        centerY,
    };

    return {
        sprite(SkinId::RegularPaperMid, paperCenter),
        sprite(iconSkin, paperCenter),
        std::move(animation),
        {
            sprite(SkinId::BannerSlot, bannerMidCenter),
            sprite(SkinId::BannerSlotMidRight, bannerRightCenter),
        },
        {
            "0",
            {
                {
                    {
                        (bannerMidCenter.x + bannerRightCenter.x) * 0.5f,
                        centerY,
                    },
                    {0.5f, 0.5f},
                    threeQuarter,
                },
                {128.0f, 64.0f},
            },
            {
                32,
                sf::Color(54, 45, 43),
                sf::Color(236, 211, 153),
                1.0f,
            },
            {6.0f, 4.0f},
        },
    };
}
}

const ResourceHudProfile& resourceHudProfile()
{
    // Reproduces the resources.ldtk reference at half scale. Runtime UI owns
    // the composition; LDtk remains an authoring reference only.
    static const ResourceHudProfile profile{
        {64.0f, 32.0f},
        {
            counter(SkinId::WoodResource, 0),
            counter(SkinId::MeatResource, 1),
            counter(
                SkinId::GoldResourceHighlight,
                2,
                Rendering::AnimationClipVisual{
                    -1,
                    128,
                    6,
                    0.0f,
                    {0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.5f},
                }),
        },
    };
    return profile;
}
}

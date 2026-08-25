#include "ResourceHud.hpp"

#include "Layout.hpp"
#include "../Rendering/AnimationSampling.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace UI
{
namespace
{
SpriteWidget atOrigin(
    SpriteWidget widget,
    sf::Vector2f origin)
{
    widget.layout = translated(widget.layout, origin);
    return widget;
}

TextWidget atOrigin(
    TextWidget widget,
    sf::Vector2f origin)
{
    widget.layout.transform =
        translated(widget.layout.transform, origin);
    return widget;
}
}

bool ResourceHud::initialize(UiAssets& assets)
{
    m_initialized = false;
    m_iconAnimations = {};
    const ResourceHudProfile& profile = resourceHudProfile();
    for (std::size_t index = 0;
         index < profile.counters.size();
         ++index)
    {
        const ResourceCounterProfile& counter = profile.counters[index];
        if (!assets.loadSprite(counter.paper.skin) ||
            !assets.loadSprite(counter.icon.skin))
        {
            std::cerr << "[ResourceHud] Resource skin is missing\n";
            return false;
        }
        for (const SpriteWidget& background : counter.valueBackground)
        {
            if (!assets.loadSprite(background.skin))
            {
                std::cerr << "[ResourceHud] Banner skin is missing\n";
                return false;
            }
        }
        if (counter.iconAnimation)
        {
            m_iconAnimations[index] =
                Rendering::asepriteAnimationClip(*counter.iconAnimation);
        }
    }

    if (!m_font.openFromFile(std::filesystem::path(
            "Assets/UI Elements/Fonts/MedievalSharp/"
            "MedievalSharp-Regular.ttf")))
    {
        std::cerr << "[ResourceHud] MedievalSharp font is missing\n";
        return false;
    }

    m_initialized = true;
    return true;
}

void ResourceHud::setViewTopLeft(sf::Vector2f viewTopLeft)
{
    m_origin = viewTopLeft + resourceHudProfile().screenOffset;
}

void ResourceHud::setModel(ResourceHudModel model)
{
    m_model = model;
}

void ResourceHud::draw(
    sf::RenderTarget& target,
    const UiAssets& assets,
    float presentationTime) const
{
    if (!m_initialized)
    {
        return;
    }

    const std::array<int, 3> values{
        m_model.wood,
        m_model.meat,
        m_model.gold,
    };
    const ResourceHudProfile& profile = resourceHudProfile();
    const auto drawSprite =
        [&target, &assets, this](const SpriteWidget& widget)
    {
        const SpriteAssetView asset = assets.sprite(widget.skin);
        if (asset)
        {
            m_spriteRenderer.draw(
                target,
                *asset.texture,
                *asset.skin,
                atOrigin(widget, m_origin));
        }
    };

    for (std::size_t i = 0; i < profile.counters.size(); ++i)
    {
        const ResourceCounterProfile& counter = profile.counters[i];
        drawSprite(counter.paper);
        for (const SpriteWidget& background : counter.valueBackground)
        {
            drawSprite(background);
        }
        const SpriteAssetView icon =
            assets.sprite(counter.icon.skin);
        if (icon)
        {
            SpriteSkin sampledSkin = *icon.skin;
            if (m_iconAnimations[i])
            {
                sampledSkin.sourceRect =
                    Rendering::animationSourceRect(
                        sampledSkin.sourceRect,
                        *m_iconAnimations[i],
                        presentationTime);
            }
            m_spriteRenderer.draw(
                target,
                *icon.texture,
                sampledSkin,
                atOrigin(counter.icon, m_origin));
        }

        TextWidget value = atOrigin(counter.valueText, m_origin);
        value.value = std::to_string(values[i]);
        m_textRenderer.draw(target, m_font, value);
    }
}
}

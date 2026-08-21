#pragma once

#include "../Rendering/RenderScene.hpp"
#include "ResourceHudProfile.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>

namespace UI
{
struct ResourceHudModel
{
    int wood = 0;
    int meat = 0;
    int gold = 0;
};

class ResourceHud
{
public:
    [[nodiscard]] bool initialize(UiAssets& assets);
    void setViewTopLeft(sf::Vector2f viewTopLeft);
    void setModel(ResourceHudModel model);

    void draw(
        sf::RenderTarget& target,
        const UiAssets& assets,
        float presentationTime) const;

private:
    sf::Font m_font;
    SpriteWidgetRenderer m_spriteRenderer;
    TextRenderer m_textRenderer;
    sf::Vector2f m_origin;
    ResourceHudModel m_model;
    std::array<std::optional<Rendering::AnimationClipVisual>, 3>
        m_iconAnimations;
    bool m_initialized = false;
};
}

#pragma once

#include "Button.hpp"
#include "ButtonVisual.hpp"
#include "SpriteWidget.hpp"
#include "UiAssets.hpp"
#include "../Entity/EntityKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <chrono>
#include <vector>

namespace UI
{
struct ArmyRosterItemModel
{
    EntityId entity;
    EntityKind kind = EntityKind::Unknown;
    bool selected = false;
};

struct ArmyRosterSelection
{
    EntityId entity;
    bool additive = false;
    bool allOfKind = false;
};

struct ArmyRosterHudAction
{
    bool consumed = false;
    ArmyRosterSelection selection;
};

// Screen-space roster prefab. Every living controllable combat entity owns a
// separate avatar Button; the widget emits semantic selection gestures only.
class ArmyRosterHud
{
public:
    [[nodiscard]] bool initialize(UiAssets& assets);
    void setModel(std::vector<ArmyRosterItemModel> model);
    void place(sf::Vector2f viewTopLeft, sf::Vector2f viewSize);
    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] ArmyRosterHudAction pointerReleased(
        sf::Vector2f point,
        bool additive);
    [[nodiscard]] bool isPointerInteractive() const;
    void draw(sf::RenderTarget& target, const UiAssets& assets) const;

private:
    struct AvatarChild
    {
        explicit AvatarChild(ArmyRosterItemModel value);

        ArmyRosterItemModel model;
        SpriteWidget visual;
        Button button;
    };

    [[nodiscard]] static SkinId avatarSkin(EntityKind kind);
    void updateLayout();

    std::vector<AvatarChild> m_children;
    SpriteWidgetRenderer m_spriteRenderer;
    ButtonColorPalette m_buttonColors;
    ButtonColorPalette m_selectedColors{
        sf::Color(255, 196, 64),
        sf::Color(255, 229, 132),
        sf::Color(204, 137, 36),
        sf::Color(255, 196, 64, 100),
    };
    sf::Vector2f m_viewTopLeft;
    sf::Vector2f m_viewSize{1920.0f, 1080.0f};
    EntityId m_lastReleased;
    std::chrono::steady_clock::time_point m_lastReleaseTime{};
    bool m_initialized = false;
};
}

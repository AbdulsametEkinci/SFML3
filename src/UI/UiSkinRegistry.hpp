#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <map>
#include <string>

namespace UI
{
enum class SkinId
{
    BigBarBase,
    BigBarFill,
    SmallBarBase,
    SmallBarFill,
    Cursor01,
    Icon09,
    Cursor04
};

struct HorizontalThreeSliceSkin
{
    std::string texturePath;
    sf::IntRect left;
    sf::IntRect center;
    sf::IntRect right;
};

struct SpriteSkin
{
    std::string texturePath;
    sf::IntRect sourceRect;
};

struct PlacementCursorSkin
{
    std::string texturePath;
    sf::IntRect topLeft;
    sf::IntRect topRight;
    sf::IntRect bottomLeft;
    sf::IntRect bottomRight;
};

struct MouseCursorSkin
{
    std::string texturePath;
    sf::IntRect sourceRect;
    sf::Vector2f hotspot;
};

class UiSkinRegistry
{
public:
    UiSkinRegistry();

    [[nodiscard]] const HorizontalThreeSliceSkin* findHorizontalThreeSlice(
        SkinId id) const;
    [[nodiscard]] const SpriteSkin* findSprite(SkinId id) const;
    [[nodiscard]] const MouseCursorSkin* findMouseCursor(
        SkinId id) const;
    [[nodiscard]] const PlacementCursorSkin* findPlacementCursor(
        SkinId id) const;

private:
    std::map<SkinId, HorizontalThreeSliceSkin> m_horizontalThreeSlices;
    std::map<SkinId, SpriteSkin> m_sprites;
    std::map<SkinId, MouseCursorSkin> m_mouseCursors;
    std::map<SkinId, PlacementCursorSkin> m_placementCursors;
};
}

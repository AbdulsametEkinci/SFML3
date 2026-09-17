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
    SpecialPaper,
    Banner,
    BigRibbonBlue,
    SwordBlue,
    SwordRed,
    BannerSlot,
    BannerSlotMidRight,
    RegularPaperMid,
    WoodResourceIcon,
    MeatResourceIcon,
    GoldResourceIcon,
    Cursor01,
    Cursor02,
    Cursor03,
    AttackOrderIcon,
    DefenceOrderIcon,
    WarriorAvatar,
    LancerAvatar,
    ArcherAvatar,
    Icon09,
    Icon12,
    Cursor04,
    Tool01,
    Tool02,
    Tool03,
    Tool04,
};

struct HorizontalThreeSliceSkin
{
    std::string texturePath;
    sf::IntRect left;
    sf::IntRect center;
    sf::IntRect right;
};

struct NineSliceSkin
{
    std::string texturePath;
    sf::IntRect topLeft;
    sf::IntRect top;
    sf::IntRect topRight;
    sf::IntRect left;
    sf::IntRect center;
    sf::IntRect right;
    sf::IntRect bottomLeft;
    sf::IntRect bottom;
    sf::IntRect bottomRight;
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
    [[nodiscard]] const NineSliceSkin* findNineSlice(SkinId id) const;
    [[nodiscard]] const SpriteSkin* findSprite(SkinId id) const;
    [[nodiscard]] const MouseCursorSkin* findMouseCursor(
        SkinId id) const;
    [[nodiscard]] const PlacementCursorSkin* findPlacementCursor(
        SkinId id) const;

private:
    std::map<SkinId, HorizontalThreeSliceSkin> m_horizontalThreeSlices;
    std::map<SkinId, NineSliceSkin> m_nineSlices;
    std::map<SkinId, SpriteSkin> m_sprites;
    std::map<SkinId, MouseCursorSkin> m_mouseCursors;
    std::map<SkinId, PlacementCursorSkin> m_placementCursors;
};
}

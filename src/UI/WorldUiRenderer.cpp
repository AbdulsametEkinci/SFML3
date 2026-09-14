#include "WorldUiRenderer.hpp"

#include "EntityUiProfile.hpp"

#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

namespace
{
constexpr sf::Color placementGridColor{255, 255, 255, 72};

void drawPlacementGrid(sf::RenderTarget& target, int gridSizePixels)
{
    if (gridSizePixels <= 0)
    {
        return;
    }

    const float gridSize = static_cast<float>(gridSizePixels);
    const sf::View& view = target.getView();
    const sf::Vector2f halfSize = view.getSize() * 0.5f;
    const sf::Vector2f topLeft = view.getCenter() - halfSize;
    const sf::Vector2f bottomRight = view.getCenter() + halfSize;
    const float firstX = std::floor(topLeft.x / gridSize) * gridSize;
    const float firstY = std::floor(topLeft.y / gridSize) * gridSize;

    sf::VertexArray lines(sf::PrimitiveType::Lines);
    for (float x = firstX; x <= bottomRight.x; x += gridSize)
    {
        lines.append(sf::Vertex{{x, topLeft.y}, placementGridColor});
        lines.append(sf::Vertex{{x, bottomRight.y}, placementGridColor});
    }
    for (float y = firstY; y <= bottomRight.y; y += gridSize)
    {
        lines.append(sf::Vertex{{topLeft.x, y}, placementGridColor});
        lines.append(sf::Vertex{{bottomRight.x, y}, placementGridColor});
    }
    target.draw(lines);
}

UI::SkinId resourceSkin(ResourceKind kind)
{
    switch (kind)
    {
    case ResourceKind::Wood:
        return UI::SkinId::WoodResourceIcon;
    case ResourceKind::Meat:
        return UI::SkinId::MeatResourceIcon;
    case ResourceKind::Gold:
        return UI::SkinId::GoldResourceIcon;
    }
    return UI::SkinId::WoodResourceIcon;
}
}

namespace UI
{
void WorldUiRenderer::setPlacementCursorProfiles(
    const std::vector<Rendering::EntityPlacementCursorProfile>& profiles)
{
    m_placementCursorSkins.fill(std::nullopt);
    for (const Rendering::EntityPlacementCursorProfile& profile : profiles)
    {
        const std::size_t index =
            static_cast<std::size_t>(profile.kind);
        if (index < m_placementCursorSkins.size())
        {
            m_placementCursorSkins[index] = profile.skin;
        }
    }
}

bool WorldUiRenderer::initialize()
{
    if (!m_assets.loadThreeSlice(SkinId::BigBarBase) ||
        !m_assets.loadSprite(SkinId::BigBarFill) ||
        !m_assets.loadThreeSlice(SkinId::SmallBarBase) ||
        !m_assets.loadSprite(SkinId::SmallBarFill) ||
        !m_assets.loadPlacementCursor(SkinId::Cursor04) ||
        !m_assets.loadSprite(SkinId::Tool01) ||
        !m_assets.loadSprite(SkinId::Tool02) ||
        !m_assets.loadSprite(SkinId::Tool03) ||
        !m_assets.loadSprite(SkinId::Tool04) ||
        !m_assets.loadSprite(SkinId::WoodResourceIcon) ||
        !m_assets.loadSprite(SkinId::MeatResourceIcon) ||
        !m_assets.loadSprite(SkinId::GoldResourceIcon))
    {
        return false;
    }
    return m_font.openFromFile(std::filesystem::path(
        "Assets/UI Elements/Fonts/MedievalSharp/"
        "MedievalSharp-Regular.ttf"));
}

void WorldUiRenderer::draw(
    sf::RenderTarget& target,
    const Presentation::WorldSnapshot& snapshot) const
{
    constexpr float popupDuration = 1.25f;
    for (const Presentation::ResourceDepositPopupState& popup :
         snapshot.resourceDepositPopups)
    {
        const float progress = std::clamp(
            popup.elapsed / popupDuration,
            0.0f,
            1.0f);
        const std::uint8_t alpha = static_cast<std::uint8_t>(
            std::round(255.0f * (1.0f - progress)));
        const sf::Vector2f anchor =
            popup.position + sf::Vector2f{0.0f, -112.0f - 36.0f * progress};
        const SkinId skinId = resourceSkin(popup.kind);
        const SpriteAssetView icon = m_assets.sprite(skinId);
        if (icon)
        {
            m_renderers.sprite.draw(
                target,
                *icon.texture,
                *icon.skin,
                {
                    skinId,
                    {{anchor.x - 22.0f, anchor.y}, {0.5f, 0.5f}, 0.5f},
                    sf::Color(255, 255, 255, alpha),
                });
        }
        m_renderers.text.draw(
            target,
            m_font,
            {
                "+" + std::to_string(popup.amount),
                {{{anchor.x + 28.0f, anchor.y}, {0.5f, 0.5f}, 1.0f},
                 {72.0f, 32.0f}},
                {24,
                 sf::Color(255, 255, 255, alpha),
                 sf::Color(31, 38, 58, alpha),
                 2.0f},
                {2.0f, 2.0f},
            });
    }

    const Presentation::BuildingPlacementPreviewState* placement =
        snapshot.buildingPlacement
            ? &*snapshot.buildingPlacement
            : nullptr;
    if (!placement)
    {
        return;
    }

    drawPlacementGrid(target, placement->gridSize);

    const std::size_t kindIndex =
        static_cast<std::size_t>(placement->kind);
    if (kindIndex >= m_placementCursorSkins.size() ||
        !m_placementCursorSkins[kindIndex])
    {
        return;
    }
    const PlacementCursorAssetView cursor =
        m_assets.placementCursor(*m_placementCursorSkins[kindIndex]);
    if (!cursor)
    {
        return;
    }

    PlacementCursorWidget widget;
    const sf::FloatRect localBounds =
        placement->placementBoundsFromPivot;
    const sf::Vector2f topLeft =
        placement->position + localBounds.position;
    const float right = topLeft.x + localBounds.size.x;
    const float bottom = topLeft.y + localBounds.size.y;
    const float topCursorAnchorY =
        topLeft.y +
        static_cast<float>(cursor.skin->topLeft.size.y);
    widget.anchors = {{
        {topLeft.x, topCursorAnchorY},
        {
            right - static_cast<float>(cursor.skin->topRight.size.x),
            topCursorAnchorY,
        },
        {topLeft.x, bottom},
        {
            right - static_cast<float>(cursor.skin->bottomRight.size.x),
            bottom,
        },
    }};
    widget.color = placement->canBuild
                       ? sf::Color::White
                       : sf::Color(235, 72, 72);
    m_placementCursorRenderer.draw(
        target,
        *cursor.texture,
        *cursor.skin,
        widget);
}
}

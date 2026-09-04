#include "WorldUiRenderer.hpp"

#include "EntityUiProfile.hpp"

#include <SFML/Graphics/VertexArray.hpp>

#include <cmath>
#include <filesystem>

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
}

namespace UI
{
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
        !m_assets.loadSprite(SkinId::Tool04))
    {
        return false;
    }
    return m_font.openFromFile(std::filesystem::path(
        "Assets/UI Elements/Fonts/MedievalSharp/"
        "MedievalSharp-Regular.ttf"));
}

void WorldUiRenderer::draw(
    sf::RenderTarget& target,
    const Presentation::WorldUiViewModel& viewModel) const
{
    if (viewModel.buildingPlacement)
    {
        drawPlacementGrid(
            target,
            viewModel.buildingPlacement->gridSize);
    }

    if (!viewModel.buildingPlacement)
    {
        return;
    }

    const EntityUiProfile& previewProfile =
        entityUiProfile(viewModel.buildingPlacement->kind);
    if (!previewProfile.placementCursor)
    {
        return;
    }
    const PlacementCursorAssetView cursor =
        m_assets.placementCursor(previewProfile.placementCursor->skin);
    if (!cursor)
    {
        return;
    }

    PlacementCursorWidget widget;
    const sf::FloatRect localBounds =
        viewModel.buildingPlacement->placementBoundsFromPivot;
    const sf::Vector2f topLeft =
        viewModel.buildingPlacement->position + localBounds.position;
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
    widget.color = viewModel.buildingPlacement->canBuild
                       ? sf::Color::White
                       : sf::Color(235, 72, 72);
    m_placementCursorRenderer.draw(
        target,
        *cursor.texture,
        *cursor.skin,
        widget);
}
}

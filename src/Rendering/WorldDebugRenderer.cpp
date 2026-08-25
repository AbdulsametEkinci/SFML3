#include "WorldDebugRenderer.hpp"

#include "ShorelineFoamBuilder.hpp"
#include "../Gameplay/InteractionAreaQueries.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>

namespace
{
constexpr sf::Color colliderColor{50, 220, 255, 220};
constexpr sf::Color activeColliderColor{90, 255, 120, 235};
constexpr sf::Color tileMaskColliderColor{255, 165, 65, 235};
constexpr sf::Color attackRangeColor{255, 75, 90, 235};
constexpr sf::Color interactionAreaColor{255, 220, 70, 235};
constexpr sf::Color rampSideColor{30, 220, 255, 245};
constexpr sf::Color portalColor{80, 255, 120, 245};
constexpr sf::Color collisionLevelBoundaryColor{190, 90, 255, 255};
constexpr sf::Color backBarrierColor{255, 220, 55, 245};
constexpr sf::Color frontBarrierColor{255, 80, 65, 245};
constexpr sf::Color rampRenderMaskColor{255, 70, 185, 245};
constexpr sf::Color protectedCellColor{255, 70, 220, 220};
constexpr sf::Color foamGroundEdgeColor{80, 235, 255, 235};
constexpr sf::Color foamWallEdgeColor{255, 155, 60, 235};

void drawLine(
    sf::RenderTarget& target,
    const LineSegment& line,
    sf::Color color)
{
    sf::VertexArray vertices(sf::PrimitiveType::Lines, 2);
    vertices[0] = sf::Vertex{line.start, color};
    vertices[1] = sf::Vertex{line.end, color};
    target.draw(vertices);
}

void drawPoint(
    sf::RenderTarget& target,
    sf::Vector2f position,
    sf::Color color)
{
    constexpr float radius = 3.5f;
    sf::CircleShape point(radius);
    point.setOrigin({radius, radius});
    point.setPosition(position);
    point.setFillColor(color);
    target.draw(point);
}

void drawAttackArea(
    sf::RenderTarget& target,
    const Presentation::DebugEntityState& entity)
{
    if (!entity.attack)
    {
        return;
    }
    const AttackProfile& attack = entity.attack->profile;
    if (attack.area.radii.x <= 0.0f ||
        attack.area.radii.y <= 0.0f)
    {
        return;
    }

    const sf::Vector2f center =
        entity.position + attack.area.localCenter;
    if (attack.area.shape == AttackAreaShape::Ellipse)
    {
        sf::CircleShape ellipse(attack.area.radii.x, 48);
        ellipse.setOrigin(
            {attack.area.radii.x, attack.area.radii.x});
        ellipse.setPosition(center);
        ellipse.setScale(
            {1.0f, attack.area.radii.y / attack.area.radii.x});
        ellipse.setFillColor(
            sf::Color{
                attackRangeColor.r,
                attackRangeColor.g,
                attackRangeColor.b,
                32});
        ellipse.setOutlineColor(attackRangeColor);
        ellipse.setOutlineThickness(1.5f);
        target.draw(ellipse);
    }
    else
    {
        constexpr std::size_t arcSegments = 32;
        constexpr float pi = 3.14159265358979323846f;
        const sf::Vector2f direction = entity.attack->direction;
        const float centerAngle = std::atan2(direction.y, direction.x);
        const float halfSectorAngle =
            std::max(attack.area.sweepDegrees, 0.0f) *
            pi / 360.0f;
        const float startAngle = centerAngle - halfSectorAngle;
        const float sectorSweep = halfSectorAngle * 2.0f;
        sf::ConvexShape sector(arcSegments + 2);
        sector.setPoint(0, center);
        for (std::size_t index = 0; index <= arcSegments; ++index)
        {
            const float ratio =
                static_cast<float>(index) /
                static_cast<float>(arcSegments);
            const float angle = startAngle + ratio * sectorSweep;
            sector.setPoint(
                index + 1,
                center + sf::Vector2f{
                             std::cos(angle) * attack.area.radii.x,
                             std::sin(angle) * attack.area.radii.y,
                         });
        }
        sector.setFillColor(
            sf::Color{
                attackRangeColor.r,
                attackRangeColor.g,
                attackRangeColor.b,
                32});
        sector.setOutlineColor(attackRangeColor);
        sector.setOutlineThickness(1.5f);
        target.draw(sector);
    }
    drawPoint(target, center, attackRangeColor);
}

void drawEntityCollider(
    sf::RenderTarget& target,
    const Presentation::DebugEntityState& entity)
{
    if (entity.collision.ellipse)
    {
        const EllipseCollider& collider = *entity.collision.ellipse;
        const sf::FloatRect bounds =
            collider.boundsAt(entity.position);
        const float diameter = std::max(bounds.size.x, bounds.size.y);
        if (diameter > 0.0f)
        {
            const sf::Color color =
                entity.activeRampId
                    ? activeColliderColor
                    : colliderColor;
            sf::CircleShape ellipse(diameter * 0.5f, 40);
            ellipse.setOrigin({diameter * 0.5f, diameter * 0.5f});
            ellipse.setPosition(
                collider.centerAt(entity.position));
            ellipse.setScale(
                {bounds.size.x / diameter, bounds.size.y / diameter});
            ellipse.setFillColor(
                sf::Color{color.r, color.g, color.b, 28});
            ellipse.setOutlineColor(color);
            ellipse.setOutlineThickness(1.5f);
            target.draw(ellipse);
            drawPoint(
                target,
                collider.centerAt(entity.position),
                color);
        }
    }

    if (entity.collision.tileMask)
    {
        for (const RectangleCollider& cell :
             entity.collision.tileMask->cells)
        {
            const sf::FloatRect bounds =
                cell.boundsAt(entity.position);
            sf::RectangleShape rectangle(bounds.size);
            rectangle.setPosition(bounds.position);
            rectangle.setFillColor(
                sf::Color{
                    tileMaskColliderColor.r,
                    tileMaskColliderColor.g,
                    tileMaskColliderColor.b,
                    32});
            rectangle.setOutlineColor(tileMaskColliderColor);
            rectangle.setOutlineThickness(1.0f);
            target.draw(rectangle);
        }
        drawPoint(
            target,
            entity.position,
            tileMaskColliderColor);
    }

    if (entity.interaction)
    {
        for (const RectangleCollider& cell :
             entity.interaction->cells)
        {
            const sf::FloatRect bounds =
                InteractionAreaQueries::cellBoundsAt(
                    *entity.interaction,
                    cell,
                    entity.position,
                    entity.horizontalFacing);
            sf::RectangleShape rectangle(bounds.size);
            rectangle.setPosition(bounds.position);
            rectangle.setFillColor(
                sf::Color{
                    interactionAreaColor.r,
                    interactionAreaColor.g,
                    interactionAreaColor.b,
                    32});
            rectangle.setOutlineColor(interactionAreaColor);
            rectangle.setOutlineThickness(1.0f);
            target.draw(rectangle);
        }
    }

    if (entity.attackRange)
    {
        for (const RectangleCollider& cell :
             entity.attackRange->cells)
        {
            const sf::FloatRect bounds =
                InteractionAreaQueries::cellBoundsAt(
                    *entity.attackRange,
                    cell,
                    entity.position,
                    entity.horizontalFacing);
            sf::RectangleShape rectangle(bounds.size);
            rectangle.setPosition(bounds.position);
            rectangle.setFillColor(
                sf::Color{
                    attackRangeColor.r,
                    attackRangeColor.g,
                    attackRangeColor.b,
                    32});
            rectangle.setOutlineColor(attackRangeColor);
            rectangle.setOutlineThickness(1.0f);
            target.draw(rectangle);
        }
    }

    drawAttackArea(target, entity);
}

void drawRamp(
    sf::RenderTarget& target,
    const Rendering::RenderRampGeometry& ramp,
    int gridSize)
{
    if (ramp.renderOcclusionMask.size() >= 3)
    {
        sf::ConvexShape renderMask(ramp.renderOcclusionMask.size());
        for (std::size_t index = 0;
             index < ramp.renderOcclusionMask.size();
             ++index)
        {
            renderMask.setPoint(index, ramp.renderOcclusionMask[index]);
        }
        renderMask.setFillColor(
            sf::Color{
                rampRenderMaskColor.r,
                rampRenderMaskColor.g,
                rampRenderMaskColor.b,
                38});
        renderMask.setOutlineColor(rampRenderMaskColor);
        renderMask.setOutlineThickness(2.0f);
        target.draw(renderMask);
    }

    sf::ConvexShape corridor(4);
    corridor.setPoint(0, ramp.upperSide.start);
    corridor.setPoint(1, ramp.upperSide.end);
    corridor.setPoint(2, ramp.lowerSide.end);
    corridor.setPoint(3, ramp.lowerSide.start);
    corridor.setFillColor(sf::Color{30, 180, 255, 24});
    target.draw(corridor);

    drawLine(target, ramp.upperSide, rampSideColor);
    drawLine(target, ramp.lowerSide, rampSideColor);
    drawLine(target, ramp.lowerPortal, portalColor);
    drawLine(target, ramp.upperPortal, portalColor);
    drawLine(target, ramp.backBarrier, backBarrierColor);
    drawLine(target, ramp.frontBarrier, frontBarrierColor);
    drawLine(
        target,
        ramp.collisionLevelBoundary,
        collisionLevelBoundaryColor);
    drawPoint(
        target,
        (ramp.collisionLevelBoundary.start +
         ramp.collisionLevelBoundary.end) *
            0.5f,
        collisionLevelBoundaryColor);

    for (const GridCell cell : ramp.protectedUpperCells)
    {
        sf::RectangleShape marker(
            {static_cast<float>(gridSize), static_cast<float>(gridSize)});
        marker.setPosition(
            {
                static_cast<float>(cell.x * gridSize),
                static_cast<float>(cell.y * gridSize),
            });
        marker.setFillColor(
            sf::Color{
                protectedCellColor.r,
                protectedCellColor.g,
                protectedCellColor.b,
                35});
        marker.setOutlineColor(protectedCellColor);
        marker.setOutlineThickness(2.0f);
        target.draw(marker);
    }
}

void drawFoamEdge(
    sf::RenderTarget& target,
    const Rendering::ShorelineEdgeCell& edge,
    int gridSize)
{
    if (gridSize <= 0)
    {
        return;
    }

    const sf::Color edgeColor =
        edge.kind == Rendering::ShorelineEdgeKind::WallGroup
            ? foamWallEdgeColor
            : foamGroundEdgeColor;
    const sf::Color stampColor{
        edgeColor.r,
        edgeColor.g,
        edgeColor.b,
        95};
    const float size = static_cast<float>(gridSize);
    sf::RectangleShape stamp({size * 3.0f, size * 3.0f});
    stamp.setPosition(
        {
            static_cast<float>((edge.cell.x - 1) * gridSize),
            static_cast<float>((edge.cell.y - 1) * gridSize),
        });
    stamp.setFillColor(sf::Color::Transparent);
    stamp.setOutlineColor(stampColor);
    stamp.setOutlineThickness(1.0f);
    target.draw(stamp);

    sf::RectangleShape center({size, size});
    center.setPosition(
        {
            static_cast<float>(edge.cell.x * gridSize),
            static_cast<float>(edge.cell.y * gridSize),
        });
    center.setFillColor(
        sf::Color{
            edgeColor.r,
            edgeColor.g,
            edgeColor.b,
            28});
    center.setOutlineColor(edgeColor);
    center.setOutlineThickness(2.0f);
    target.draw(center);
    drawPoint(
        target,
        {
            (static_cast<float>(edge.cell.x) + 0.5f) * size,
            (static_cast<float>(edge.cell.y) + 0.5f) * size,
        },
        edgeColor);
}
}

namespace Rendering
{
void WorldDebugRenderer::draw(
    sf::RenderTarget& target,
    const MapRuntime& map,
    const RenderScene& scene,
    const Presentation::WorldDebugSnapshot& snapshot) const
{
    for (const ShorelineEdgeCell& edge :
         ShorelineFoamBuilder{}.findEdgeCells(map))
    {
        drawFoamEdge(target, edge, map.gridSize);
    }

    for (const RenderRampGeometry& ramp : scene.ramps)
    {
        drawRamp(target, ramp, map.gridSize);
    }

    for (const Presentation::DebugEntityState& actor : snapshot.entities)
    {
        drawEntityCollider(target, actor);
    }
}
}

#include "WorldDebugRenderer.hpp"

#include "EntityRenderPartBuilder.hpp"

#include "../Entity/SceneEntity.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>

namespace
{
constexpr sf::Color collisionColor{50, 220, 255, 210};
constexpr sf::Color upperOffsetColor{255, 220, 55, 230};
constexpr sf::Color lowerOffsetColor{255, 80, 220, 230};
constexpr sf::Color wallOffsetColor{150, 90, 255, 150};
constexpr sf::Color rampSideColor{60, 230, 255, 235};
constexpr sf::Color rampMiddleColor{255, 220, 55, 245};
constexpr sf::Color rampGroundColor{255, 80, 65, 245};

void drawLine(
    sf::RenderTarget& target,
    sf::Vector2f start,
    sf::Vector2f end,
    sf::Color color)
{
    sf::VertexArray line(sf::PrimitiveType::Lines, 2);
    line[0] = sf::Vertex{start, color};
    line[1] = sf::Vertex{end, color};
    target.draw(line);
}

void drawPoint(sf::RenderTarget& target, sf::Vector2f point, sf::Color color)
{
    constexpr float radius = 3.5f;
    sf::CircleShape marker(radius);
    marker.setOrigin({radius, radius});
    marker.setPosition(point);
    marker.setFillColor(color);
    target.draw(marker);
}

void drawCollisionShape(
    sf::RenderTarget& target,
    const BaseEntity& entity,
    sf::Color color)
{
    const sf::FloatRect bounds = entity.getWorldCollisionRect();
    if (bounds.size.x <= 0.0f || bounds.size.y <= 0.0f)
    {
        return;
    }

    if (entity.getCollisionShape() == CollisionShape::Ellipse)
    {
        const float diameter = std::max(bounds.size.x, bounds.size.y);
        if (diameter <= 0.0f)
        {
            return;
        }

        sf::CircleShape ellipse(diameter * 0.5f, 40);
        ellipse.setOrigin({diameter * 0.5f, diameter * 0.5f});
        ellipse.setPosition(
            bounds.position + sf::Vector2f{bounds.size.x * 0.5f, bounds.size.y * 0.5f});
        ellipse.setScale({bounds.size.x / diameter, bounds.size.y / diameter});
        ellipse.setFillColor(sf::Color{color.r, color.g, color.b, 30});
        ellipse.setOutlineColor(color);
        ellipse.setOutlineThickness(1.5f);
        target.draw(ellipse);
        return;
    }

    sf::RectangleShape rectangle(bounds.size);
    rectangle.setPosition(bounds.position);
    rectangle.setFillColor(sf::Color{color.r, color.g, color.b, 25});
    rectangle.setOutlineColor(color);
    rectangle.setOutlineThickness(1.5f);
    target.draw(rectangle);
}

sf::Color partOffsetColor(Rendering::EntityRenderPartKind kind)
{
    switch (kind)
    {
    case Rendering::EntityRenderPartKind::Upper:
        return upperOffsetColor;
    case Rendering::EntityRenderPartKind::Lower:
        return lowerOffsetColor;
    }
    return upperOffsetColor;
}

void drawPartOffsets(
    sf::RenderTarget& target,
    const std::vector<Rendering::RenderActor>& actors)
{
    const Rendering::EntityRenderPartSet partSet =
        Rendering::EntityRenderPartBuilder{}.build(actors);

    for (const Rendering::EntityRenderPart& part : partSet.parts)
    {
        if (!part.actor.visual)
        {
            continue;
        }

        const sf::Color color = partOffsetColor(part.kind);
        const float spriteLeft = part.sortPoint.x - part.localSortOffset.x;
        const float spriteRight = spriteLeft + part.actor.visual->displaySize.x;
        drawLine(
            target,
            {spriteLeft, part.sortPoint.y},
            {spriteRight, part.sortPoint.y},
            color);
        drawPoint(target, part.sortPoint, color);
    }
}

void drawRampPoints(
    sf::RenderTarget& target,
    const RampPointData& points)
{
    sf::ConvexShape area(4);
    area.setPoint(0, points.sideA.start);
    area.setPoint(1, points.sideA.end);
    area.setPoint(2, points.sideB.end);
    area.setPoint(3, points.sideB.start);
    area.setFillColor(sf::Color{50, 180, 255, 24});
    target.draw(area);

    drawLine(target, points.sideA.start, points.sideA.end, rampSideColor);
    drawLine(target, points.sideB.start, points.sideB.end, rampSideColor);
    drawLine(target, points.entrance.start, points.entrance.end, rampSideColor);
    drawLine(target, points.exit.start, points.exit.end, rampSideColor);
    drawLine(target, points.offset.start, points.offset.end, rampMiddleColor);
    drawLine(target, points.ground.start, points.ground.end, rampGroundColor);

    drawPoint(target, points.sideA.start, rampSideColor);
    drawPoint(target, points.sideA.end, rampSideColor);
    drawPoint(target, points.sideB.start, rampSideColor);
    drawPoint(target, points.sideB.end, rampSideColor);
}
}

namespace Rendering
{
void WorldDebugRenderer::draw(
    sf::RenderTarget& target,
    const TerrainSortLayout& layout,
    const std::vector<RenderActor>& actors) const
{
    for (const WallBand& band : layout.wallBands)
    {
        drawLine(
            target,
            {band.boundary.leftX, band.boundary.y},
            {band.boundary.rightX, band.boundary.y},
            wallOffsetColor);
    }

    drawPartOffsets(target, actors);

    for (const RenderActor& actor : actors)
    {
        if (!actor.entity)
        {
            continue;
        }

        drawCollisionShape(target, *actor.entity, collisionColor);

        const auto* sceneEntity = dynamic_cast<const SceneEntity*>(actor.entity);
        if (!sceneEntity)
        {
            continue;
        }

        const std::optional<RampPointData> points =
            sceneEntity->getWorldRampPoints();
        if (!points)
        {
            continue;
        }
        drawRampPoints(target, *points);
    }
}
}

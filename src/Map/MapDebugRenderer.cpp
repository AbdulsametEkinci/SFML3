#include "MapDebugRenderer.hpp"

#include "TerrainAlgorithms.hpp"
#include "TraversalGeometry.hpp"
#include "../Entity/SceneEntity.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <cmath>

namespace
{
float mapPixelWidth(const MapRuntime& map)
{
    return static_cast<float>(map.width * map.gridSize);
}

sf::Vector2f rectCenter(const sf::FloatRect& rect)
{
    return {
        rect.position.x + rect.size.x * 0.5f,
        rect.position.y + rect.size.y * 0.5f,
    };
}

void drawCollisionShape(
    sf::RenderTarget& target,
    const sf::FloatRect& rect,
    CollisionShape shape,
    sf::Color fillColor,
    sf::Color outlineColor,
    float outlineThickness)
{
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
    {
        return;
    }

    if (shape == CollisionShape::Ellipse)
    {
        const float diameter = std::max(rect.size.x, rect.size.y);
        sf::CircleShape ellipse(diameter * 0.5f, 72);
        ellipse.setOrigin({diameter * 0.5f, diameter * 0.5f});
        ellipse.setScale({rect.size.x / diameter, rect.size.y / diameter});
        ellipse.setPosition(rectCenter(rect));
        ellipse.setFillColor(fillColor);
        ellipse.setOutlineThickness(outlineThickness);
        ellipse.setOutlineColor(outlineColor);
        target.draw(ellipse);
        return;
    }

    sf::RectangleShape rectangle;
    rectangle.setPosition(rect.position);
    rectangle.setSize(rect.size);
    rectangle.setFillColor(fillColor);
    rectangle.setOutlineThickness(outlineThickness);
    rectangle.setOutlineColor(outlineColor);
    target.draw(rectangle);
}

void drawSortMarker(sf::RenderTarget& target, float sortY, const sf::FloatRect& anchor, sf::Color color)
{
    const float width = std::max(24.0f, anchor.size.x);
    sf::RectangleShape marker;
    marker.setSize({width, 2.0f});
    marker.setPosition({anchor.position.x + anchor.size.x * 0.5f - width * 0.5f, sortY - 1.0f});
    marker.setFillColor(color);
    target.draw(marker);
}

void drawHorizontalSegment(sf::RenderTarget& target, const LineSegment& segment, sf::Color color)
{
    sf::RectangleShape line;
    line.setSize({std::abs(segment.end.x - segment.start.x), 2.0f});
    line.setPosition({std::min(segment.start.x, segment.end.x), segment.start.y - 1.0f});
    line.setFillColor(color);
    target.draw(line);
}

void drawTraversalSurface(
    sf::RenderTarget& target,
    const TraversalSurface& surface,
    bool active)
{
    const auto points = TraversalGeometry::polygon(surface);
    sf::ConvexShape polygon;
    polygon.setPointCount(points.size());
    for (std::size_t i = 0; i < points.size(); ++i)
    {
        polygon.setPoint(i, points[i]);
    }

    polygon.setFillColor(active ? sf::Color(64, 255, 168, 68) : sf::Color(64, 196, 255, 42));
    polygon.setOutlineColor(active ? sf::Color(64, 255, 168, 230) : sf::Color(64, 196, 255, 190));
    polygon.setOutlineThickness(2.0f);
    target.draw(polygon);

    drawHorizontalSegment(target, surface.offset, sf::Color(255, 216, 64, 230));
    drawHorizontalSegment(target, surface.ground, sf::Color(255, 112, 64, 230));
}
}

void MapDebugRenderer::draw(
    sf::RenderTarget& target,
    const MapRuntime& map,
    const Hero& hero,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities)
{
    if (const CollisionMask* mask = TerrainAlgorithms::findCollisionMask(map, hero.currentLevel))
    {
        sf::RectangleShape cellShape;
        cellShape.setSize({static_cast<float>(map.gridSize), static_cast<float>(map.gridSize)});
        cellShape.setOutlineThickness(1.0f);
        cellShape.setOutlineColor(sf::Color(255, 255, 255, 28));

        for (int y = 0; y < mask->height; ++y)
        {
            for (int x = 0; x < mask->width; ++x)
            {
                const std::size_t idx = static_cast<std::size_t>(y * mask->width + x);
                if (idx >= mask->walkable.size() || idx >= mask->blocked.size())
                {
                    continue;
                }

                if (!mask->walkable[idx] && !mask->blocked[idx])
                {
                    continue;
                }

                cellShape.setPosition({static_cast<float>(x * map.gridSize), static_cast<float>(y * map.gridSize)});
                cellShape.setFillColor(mask->blocked[idx] ? sf::Color(255, 64, 64, 82) : sf::Color(64, 255, 96, 42));
                target.draw(cellShape);
            }
        }
    }

    for (const OccluderGroup& group : map.occluderGroups)
    {
        if (group.targetLevel != hero.currentLevel)
        {
            continue;
        }

        sf::RectangleShape groupCell;
        groupCell.setSize({static_cast<float>(map.gridSize), static_cast<float>(map.gridSize)});
        groupCell.setFillColor(sf::Color(92, 92, 255, 42));
        groupCell.setOutlineThickness(2.0f);
        groupCell.setOutlineColor(sf::Color(190, 96, 255, 150));

        for (const GridPos& cell : group.visualCells)
        {
            groupCell.setPosition({static_cast<float>(cell.x * map.gridSize), static_cast<float>(cell.y * map.gridSize)});
            target.draw(groupCell);
        }

        sf::RectangleShape sortLine;
        sortLine.setSize({mapPixelWidth(map), 2.0f});
        sortLine.setPosition({0.0f, group.sortY});
        sortLine.setFillColor(sf::Color(172, 96, 255, 210));
        target.draw(sortLine);
    }

    for (const std::unique_ptr<BaseEntity>& entity : sceneEntities)
    {
        if (!entity)
        {
            continue;
        }

        const sf::FloatRect collision = entity->getWorldCollisionRect();
        const bool currentLevel = entity->getCurrentLevel() == hero.currentLevel;
        drawCollisionShape(
            target,
            collision,
            entity->getCollisionShape(),
            currentLevel ? sf::Color(32, 224, 255, 54) : sf::Color(120, 148, 255, 28),
            currentLevel ? sf::Color(32, 224, 255, 230) : sf::Color(120, 148, 255, 130),
            currentLevel ? 2.0f : 1.0f);
        drawSortMarker(
            target,
            entity->getSortY(),
            collision,
            currentLevel ? sf::Color(32, 224, 255, 210) : sf::Color(120, 148, 255, 120));

        const auto* sceneEntity = dynamic_cast<const SceneEntity*>(entity.get());
        if (sceneEntity)
        {
            const std::optional<TraversalSurface> surface = sceneEntity->getWorldTraversalSurface();
            if (surface)
            {
                const bool active =
                    sceneEntity->getCurrentLevel() == hero.getCurrentLevel() &&
                    TraversalGeometry::overlaps(hero.getWorldCollisionRect(), hero.getCollisionShape(), *surface);
                drawTraversalSurface(target, *surface, active);
            }
        }
    }

    const sf::FloatRect collision = hero.getWorldCollisionRect();
    drawCollisionShape(
        target,
        collision,
        hero.getCollisionShape(),
        sf::Color(255, 255, 255, 28),
        sf::Color(255, 236, 80, 230),
        2.0f);

    sf::RectangleShape sortLine;
    sortLine.setSize({mapPixelWidth(map), 2.0f});
    sortLine.setPosition({0.0f, hero.getSortY()});
    sortLine.setFillColor(sf::Color(255, 255, 255, 230));
    target.draw(sortLine);
}

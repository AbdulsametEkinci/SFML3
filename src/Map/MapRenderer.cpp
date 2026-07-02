#include "MapRenderer.hpp"

#include "TerrainAlgorithms.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
#include <set>
#include <vector>

namespace
{
enum class DrawCommandKind
{
    Package,
    StaticEntity,
    DynamicEntity
};

struct DynamicDrawActor
{
    const BaseEntity* entity = nullptr;
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::Package;
    float sortY = 0.0f;
    int level = 0;
    std::size_t stableOrder = 0;
    const OccluderGroup* package = nullptr;
    const StaticEntity* staticEntity = nullptr;
    const BaseEntity* dynamicEntity = nullptr;
};

float mapPixelWidth(const MapRuntime& map)
{
    return static_cast<float>(map.width * map.gridSize);
}

bool comparePackageDrawOrder(const OccluderGroup* lhs, const OccluderGroup* rhs)
{
    if (!lhs || !rhs)
    {
        return lhs < rhs;
    }

    if (lhs->sortY != rhs->sortY)
    {
        return lhs->sortY < rhs->sortY;
    }

    if (lhs->sourceLevel != rhs->sourceLevel)
    {
        return lhs->sourceLevel < rhs->sourceLevel;
    }

    return lhs->stableOrder < rhs->stableOrder;
}

std::vector<const OccluderGroup*> collectPackagesForTargetLevel(const MapRuntime& map, int targetLevel)
{
    std::vector<const OccluderGroup*> packages;

    for (const OccluderGroup& group : map.occluderGroups)
    {
        if (group.targetLevel == targetLevel)
        {
            packages.push_back(&group);
        }
    }

    std::sort(packages.begin(), packages.end(), comparePackageDrawOrder);
    return packages;
}

int commandKindPriority(DrawCommandKind kind)
{
    switch (kind)
    {
    case DrawCommandKind::Package:
        return 0;
    case DrawCommandKind::StaticEntity:
        return 1;
    case DrawCommandKind::DynamicEntity:
        return 2;
    }

    return 0;
}

bool compareDrawCommands(const DrawCommand& lhs, const DrawCommand& rhs)
{
    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    const int lhsPriority = commandKindPriority(lhs.kind);
    const int rhsPriority = commandKindPriority(rhs.kind);
    if (lhsPriority != rhsPriority)
    {
        return lhsPriority < rhsPriority;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

std::vector<DrawCommand> buildDrawCommands(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    const std::vector<DynamicDrawActor>& dynamicActors,
    int streamLevel)
{
    std::vector<DrawCommand> commands;
    commands.reserve(packages.size() + staticEntities.size() + dynamicActors.size());

    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::Package;
        command.sortY = package->sortY;
        command.level = package->sourceLevel;
        command.stableOrder = package->stableOrder;
        command.package = package;
        commands.push_back(command);
    }

    std::size_t staticOrder = 0;
    for (const std::unique_ptr<StaticEntity>& entity : staticEntities)
    {
        if (!entity || entity->getCurrentLevel() != streamLevel)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::StaticEntity;
        command.sortY = entity->getSortY();
        command.level = entity->getCurrentLevel();
        command.stableOrder = staticOrder++;
        command.staticEntity = entity.get();
        commands.push_back(command);
    }

    for (const DynamicDrawActor& actor : dynamicActors)
    {
        if (!actor.entity || actor.level != streamLevel)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::DynamicEntity;
        command.sortY = actor.sortY;
        command.level = actor.level;
        command.stableOrder = actor.stableOrder;
        command.dynamicEntity = actor.entity;
        commands.push_back(command);
    }

    std::sort(commands.begin(), commands.end(), compareDrawCommands);
    return commands;
}

std::set<const VisualTile*> collectPackagedTiles(const std::vector<const OccluderGroup*>& packages)
{
    std::set<const VisualTile*> packagedTiles;
    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        for (const VisualTile* tile : package->visualTiles)
        {
            packagedTiles.insert(tile);
        }
    }

    return packagedTiles;
}

void drawPackage(
    sf::RenderTarget& target,
    const TextureManager& textures,
    const OccluderGroup& package)
{
    std::vector<const VisualTile*> tiles = package.visualTiles;
    std::sort(
        tiles.begin(),
        tiles.end(),
        [](const VisualTile* lhs, const VisualTile* rhs)
        {
            if (!lhs || !rhs)
            {
                return lhs < rhs;
            }

            if (lhs->levelIndex != rhs->levelIndex)
            {
                return lhs->levelIndex < rhs->levelIndex;
            }

            return lhs->stableOrder < rhs->stableOrder;
        });

    for (const VisualTile* tile : tiles)
    {
        if (!tile)
        {
            continue;
        }

        const sf::Texture* texture = textures.get(tile->tilesetUid);
        if (!texture)
        {
            continue;
        }

        sf::Sprite sprite(*texture, tile->textureRect);
        sprite.setPosition(tile->position);
        target.draw(sprite);
    }
}
}

void MapRenderer::draw(
    sf::RenderTarget& target,
    const MapRuntime& map,
    const TextureManager& textures,
    const Hero& hero,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    bool debugOverlay) const
{
    std::vector<const OccluderGroup*> allPackages;
    allPackages.reserve(map.occluderGroups.size());
    for (const OccluderGroup& package : map.occluderGroups)
    {
        allPackages.push_back(&package);
    }
    const std::set<const VisualTile*> packagedTiles = collectPackagedTiles(allPackages);

    const std::vector<DynamicDrawActor> dynamicActors = {
        {&hero, hero.currentLevel, hero.getSortY(), 0},
    };

    for (const TerrainLevel& level : map.levels)
    {
        for (const VisualTile& tile : level.visualTiles)
        {
            if (packagedTiles.find(&tile) != packagedTiles.end())
            {
                continue;
            }

            drawTile(target, textures, tile);
        }
    }

    for (const TerrainLevel& level : map.levels)
    {
        const std::vector<const OccluderGroup*> packages = collectPackagesForTargetLevel(map, level.index);
        const std::vector<DrawCommand> drawCommands =
            buildDrawCommands(packages, staticEntities, dynamicActors, level.index);

        for (const DrawCommand& command : drawCommands)
        {
            switch (command.kind)
            {
            case DrawCommandKind::Package:
                if (command.package)
                {
                    drawPackage(target, textures, *command.package);
                }
                break;
            case DrawCommandKind::StaticEntity:
                if (command.staticEntity)
                {
                    command.staticEntity->draw(target);
                }
                break;
            case DrawCommandKind::DynamicEntity:
                if (command.dynamicEntity)
                {
                    command.dynamicEntity->draw(target);
                }
                break;
            }
        }
    }

    if (debugOverlay)
    {
        drawDebug(target, map, hero);
    }
}

void MapRenderer::drawTile(sf::RenderTarget& target, const TextureManager& textures, const VisualTile& tile) const
{
    const sf::Texture* texture = textures.get(tile.tilesetUid);
    if (!texture)
    {
        return;
    }

    sf::Sprite sprite(*texture, tile.textureRect);
    sprite.setPosition(tile.position);
    target.draw(sprite);
}

void MapRenderer::drawDebug(sf::RenderTarget& target, const MapRuntime& map, const Hero& hero) const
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

    const sf::FloatRect collision = hero.getWorldCollisionRect();
    sf::RectangleShape heroRect;
    heroRect.setPosition(collision.position);
    heroRect.setSize(collision.size);
    heroRect.setFillColor(sf::Color(255, 255, 255, 28));
    heroRect.setOutlineThickness(2.0f);
    heroRect.setOutlineColor(sf::Color(255, 236, 80, 230));
    target.draw(heroRect);

    sf::RectangleShape sortLine;
    sortLine.setSize({mapPixelWidth(map), 2.0f});
    sortLine.setPosition({0.0f, hero.getSortY()});
    sortLine.setFillColor(sf::Color(255, 255, 255, 230));
    target.draw(sortLine);
}

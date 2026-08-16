#include "WorldRenderer.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <filesystem>
#include <iostream>
#include <set>

namespace Rendering
{
bool WorldRenderer::initialize(
    const std::string& ldtkPath,
    const MapRuntime& map)
{
    m_scene = {};
    m_textures.clear();
    if (!RenderSceneLoader{}.loadFromFile(ldtkPath, map, m_scene))
    {
        return false;
    }

    std::set<int> requiredTilesets;
    for (const TerrainTileVisual& tile : m_scene.tiles)
    {
        requiredTilesets.insert(tile.tilesetUid);
    }
    for (const EntityVisual& entity : m_scene.entities)
    {
        requiredTilesets.insert(entity.tilesetUid);
    }
    for (const OnRampTileGroup& group : m_scene.onRampTileGroups)
    {
        for (const TerrainTileVisual& tile : group.tiles)
        {
            requiredTilesets.insert(tile.tilesetUid);
        }
    }
    for (const TilesetAsset& tileset : m_scene.tilesets)
    {
        if (requiredTilesets.find(tileset.uid) == requiredTilesets.end())
        {
            continue;
        }

        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromFile(std::filesystem::path(tileset.path)))
        {
            std::cerr << "[WorldRenderer] Texture could not be loaded: "
                      << tileset.path << "\n";
            return false;
        }
        m_textures[tileset.uid] = std::move(texture);
        requiredTilesets.erase(tileset.uid);
    }

    if (!requiredTilesets.empty())
    {
        std::cerr << "[WorldRenderer] Missing tileset uid="
                  << *requiredTilesets.begin() << "\n";
        return false;
    }
    return true;
}

void WorldRenderer::draw(
    sf::RenderTarget& target,
    const std::vector<RenderActor>& actors) const
{
    const RenderQueue queue = RenderQueueBuilder{}.build(m_scene, actors);
    const auto drawEntityPart =
        [this, &target](const EntityPartCommand& part)
    {
        const sf::Texture* texture = findTexture(part.tilesetUid);
        if (!texture || part.sourceRect.size.x <= 0 ||
            part.sourceRect.size.y <= 0)
        {
            return;
        }

        sf::Sprite sprite(*texture, part.sourceRect);
        sprite.setPosition(part.position);
        sprite.setScale(part.scale);
        target.draw(sprite);
    };

    for (const DrawCommand& command : queue.commands)
    {
        if (command.kind == DrawCommandKind::TerrainTile && command.tile)
        {
            const sf::Texture* texture =
                findTexture(command.tile->tilesetUid);
            if (!texture)
            {
                continue;
            }

            sf::Sprite sprite(*texture, command.tile->sourceRect);
            sprite.setPosition(command.tile->position);
            target.draw(sprite);
        }

        for (const EntityPartCommand& part : command.entityParts)
        {
            drawEntityPart(part);
        }
    }
}

int WorldRenderer::pixelWidth() const
{
    return m_scene.pixelWidth;
}

int WorldRenderer::pixelHeight() const
{
    return m_scene.pixelHeight;
}

const sf::Texture* WorldRenderer::findTexture(int tilesetUid) const
{
    const auto found = m_textures.find(tilesetUid);
    return found != m_textures.end() ? found->second.get() : nullptr;
}
}

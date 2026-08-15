#include "TextureStore.hpp"

#include <filesystem>
#include <iostream>
#include <set>

namespace Rendering
{
bool TextureStore::loadRequired(const LdtkVisualScene& scene)
{
    std::set<int> required;
    for (const VisualTile& tile : scene.tiles)
    {
        required.insert(tile.tilesetUid);
    }
    for (const EntityVisual& entity : scene.entities)
    {
        required.insert(entity.tilesetUid);
    }

    bool loadedAll = true;
    for (const VisualTileset& tileset : scene.tilesets)
    {
        if (required.find(tileset.uid) == required.end())
        {
            continue;
        }

        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromFile(std::filesystem::path(tileset.resolvedPath)))
        {
            std::cerr << "[TextureStore] Failed: " << tileset.resolvedPath << "\n";
            loadedAll = false;
            continue;
        }

        std::cout << "[TextureStore] Loaded " << tileset.identifier << "\n";
        m_textures[tileset.uid] = std::move(texture);
        required.erase(tileset.uid);
    }

    for (int missingUid : required)
    {
        std::cerr << "[TextureStore] Missing tileset uid=" << missingUid << "\n";
        loadedAll = false;
    }
    return loadedAll;
}

const sf::Texture* TextureStore::find(int tilesetUid) const
{
    const auto found = m_textures.find(tilesetUid);
    return found != m_textures.end() ? found->second.get() : nullptr;
}
}

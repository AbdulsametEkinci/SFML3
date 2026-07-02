#include "TextureManager.hpp"

#include <filesystem>
#include <iostream>

bool TextureManager::load(int tilesetUid, const std::string& path)
{
    if (tilesetUid < 0 || path.empty())
    {
        return false;
    }

    auto texture = std::make_unique<sf::Texture>();
    if (!texture->loadFromFile(std::filesystem::path(path)))
    {
        std::cerr << "[TextureManager] Failed to load tileset " << tilesetUid << ": " << path << "\n";
        return false;
    }

    m_textures[tilesetUid] = std::move(texture);
    std::cout << "[TextureManager] Loaded tileset " << tilesetUid << ": " << path << "\n";
    return true;
}

const sf::Texture* TextureManager::get(int tilesetUid) const
{
    const auto found = m_textures.find(tilesetUid);
    return found != m_textures.end() ? found->second.get() : nullptr;
}

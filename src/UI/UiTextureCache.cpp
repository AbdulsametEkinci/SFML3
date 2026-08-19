#include "UiTextureCache.hpp"

#include <filesystem>
#include <iostream>

namespace UI
{
bool UiTextureCache::load(const std::string& path)
{
    if (find(path))
    {
        return true;
    }

    auto texture = std::make_unique<sf::Texture>();
    if (!texture->loadFromFile(std::filesystem::path(path)))
    {
        std::cerr << "[UiTextureCache] Texture could not be loaded: "
                  << path << "\n";
        return false;
    }

    // UI assets are pixel art. Filtering would introduce seams between
    // adjacent slice instances, especially at fractional UI scales.
    texture->setSmooth(false);
    m_textures.emplace(path, std::move(texture));
    return true;
}

const sf::Texture* UiTextureCache::find(const std::string& path) const
{
    const auto found = m_textures.find(path);
    return found != m_textures.end() ? found->second.get() : nullptr;
}
}

#pragma once

#include <SFML/Graphics/Texture.hpp>

#include <memory>
#include <string>
#include <unordered_map>

class TextureManager
{
public:
    [[nodiscard]] bool load(int tilesetUid, const std::string& path);
    [[nodiscard]] std::shared_ptr<const sf::Texture> get(int tilesetUid) const;

private:
    std::unordered_map<int, std::shared_ptr<const sf::Texture>> m_textures;
};

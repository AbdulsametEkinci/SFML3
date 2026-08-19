#pragma once

#include <SFML/Graphics/Texture.hpp>

#include <map>
#include <memory>
#include <string>

namespace UI
{
class UiTextureCache
{
public:
    [[nodiscard]] bool load(const std::string& path);
    [[nodiscard]] const sf::Texture* find(const std::string& path) const;

private:
    std::map<std::string, std::unique_ptr<sf::Texture>> m_textures;
};
}

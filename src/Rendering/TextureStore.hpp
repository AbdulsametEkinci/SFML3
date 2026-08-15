#pragma once

#include "LdtkVisualScene.hpp"

#include <SFML/Graphics/Texture.hpp>

#include <map>
#include <memory>

namespace Rendering
{
class TextureStore
{
public:
    [[nodiscard]] bool loadRequired(const LdtkVisualScene& scene);
    [[nodiscard]] const sf::Texture* find(int tilesetUid) const;

private:
    std::map<int, std::unique_ptr<sf::Texture>> m_textures;
};
}

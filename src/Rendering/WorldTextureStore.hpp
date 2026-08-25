#pragma once

#include "RenderScene.hpp"

#include <SFML/Graphics/Texture.hpp>

#include <map>
#include <memory>

namespace Rendering
{
class WorldTextureStore
{
public:
    [[nodiscard]] bool loadRequiredTextures(const RenderScene& scene);
    [[nodiscard]] const sf::Texture* find(int tilesetUid) const;

private:
    std::map<int, std::unique_ptr<sf::Texture>> m_textures;
};
}

#pragma once

#include "RenderQueue.hpp"
#include "RenderScene.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Rendering
{
class WorldRenderer
{
public:
    [[nodiscard]] bool initialize(
        const std::string& ldtkPath,
        const MapRuntime& map);

    void draw(
        sf::RenderTarget& target,
        const std::vector<RenderActor>& actors) const;

    [[nodiscard]] int pixelWidth() const;
    [[nodiscard]] int pixelHeight() const;

private:
    [[nodiscard]] const sf::Texture* findTexture(int tilesetUid) const;

    RenderScene m_scene;
    std::map<int, std::unique_ptr<sf::Texture>> m_textures;
};
}

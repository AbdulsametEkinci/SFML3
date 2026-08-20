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
    [[nodiscard]] bool initialize(RenderScene scene);

    void draw(
        sf::RenderTarget& target,
        const Presentation::RenderSnapshot& snapshot,
        float animationTime) const;

    [[nodiscard]] int pixelWidth() const;
    [[nodiscard]] int pixelHeight() const;
    [[nodiscard]] const RenderScene& scene() const;

private:
    [[nodiscard]] const sf::Texture* findTexture(int tilesetUid) const;

    RenderScene m_scene;
    std::map<int, std::unique_ptr<sf::Texture>> m_textures;
};
}

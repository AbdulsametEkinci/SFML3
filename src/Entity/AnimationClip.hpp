#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <memory>

namespace Animation
{
struct Clip
{
    std::shared_ptr<const sf::Texture> texture;
    int frameCount = 1;
    float framesPerSecond = 8.0f;
    bool loop = true;

    [[nodiscard]] bool isValid() const
    {
        return texture && frameCount > 0 && framesPerSecond > 0.0f;
    }

    [[nodiscard]] float frameDuration() const
    {
        return isValid() ? 1.0f / framesPerSecond : 0.0f;
    }

    [[nodiscard]] sf::IntRect frameRect(int frameIndex) const
    {
        if (!isValid())
        {
            return {};
        }

        const sf::Vector2u textureSize = texture->getSize();
        const int safeFrame = frameIndex < 0 ? 0 : frameIndex % frameCount;
        const int frameWidth = static_cast<int>(textureSize.x) / frameCount;
        const int frameHeight = static_cast<int>(textureSize.y);
        return {
            {safeFrame * frameWidth, 0},
            {frameWidth, frameHeight},
        };
    }
};
}

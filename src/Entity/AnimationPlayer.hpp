#pragma once

#include "AnimationClip.hpp"

namespace Animation
{
class Player
{
public:
    void play(const Clip& clip, bool restart = false);
    void update(float dt);

    [[nodiscard]] const Clip* currentClip() const;
    [[nodiscard]] std::shared_ptr<const sf::Texture> currentTexture() const;
    [[nodiscard]] sf::IntRect currentFrameRect() const;
    [[nodiscard]] bool isFinished() const;

private:
    const Clip* m_clip = nullptr;
    float m_elapsed = 0.0f;
    int m_currentFrame = 0;
    bool m_finished = false;
};
}

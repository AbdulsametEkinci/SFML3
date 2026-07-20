#include "AnimationPlayer.hpp"

#include <algorithm>

namespace Animation
{
void Player::play(const Clip& clip, bool restart)
{
    if (m_clip == &clip && !restart)
    {
        return;
    }

    m_clip = &clip;
    m_elapsed = 0.0f;
    m_currentFrame = 0;
    m_finished = false;
}

void Player::update(float dt)
{
    if (!m_clip || !m_clip->isValid() || m_finished)
    {
        return;
    }

    m_elapsed += dt;
    const float frameDuration = m_clip->frameDuration();
    if (frameDuration <= 0.0f)
    {
        return;
    }

    int frame = static_cast<int>(m_elapsed / frameDuration);
    if (m_clip->loop)
    {
        frame %= m_clip->frameCount;
    }
    else if (frame >= m_clip->frameCount)
    {
        frame = m_clip->frameCount - 1;
        m_finished = true;
    }

    m_currentFrame = std::max(frame, 0);
}

const Clip* Player::currentClip() const
{
    return m_clip;
}

std::shared_ptr<const sf::Texture> Player::currentTexture() const
{
    return m_clip ? m_clip->texture : nullptr;
}

sf::IntRect Player::currentFrameRect() const
{
    return m_clip ? m_clip->frameRect(m_currentFrame) : sf::IntRect{};
}

bool Player::isFinished() const
{
    return m_finished;
}
}

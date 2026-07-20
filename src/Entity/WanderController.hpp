#pragma once

#include "SceneEntity.hpp"

#include <random>

class WanderController
{
public:
    struct Settings
    {
        float minDecisionSeconds = 0.6f;
        float maxDecisionSeconds = 1.8f;
        float idleChance = 0.35f;
    };

    explicit WanderController(unsigned int seed, Settings settings = {});

    void update(SceneEntity& entity, float dt);

private:
    void chooseNextVelocity(SceneEntity& entity);

    Settings m_settings;
    std::mt19937 m_random;
    sf::Vector2f m_velocity;
    float m_decisionTimer = 0.0f;
};

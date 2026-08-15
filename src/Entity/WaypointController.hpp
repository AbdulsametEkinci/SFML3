#pragma once

#include "SceneEntity.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

class WaypointController
{
public:
    explicit WaypointController(std::vector<sf::Vector2f> targets, bool loop = true);

    void update(SceneEntity& entity, float dt);
    [[nodiscard]] bool empty() const;

private:
    std::vector<sf::Vector2f> m_targets;
    std::size_t m_nextTarget = 0;
    bool m_loop = true;
};

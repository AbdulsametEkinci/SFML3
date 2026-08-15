#pragma once

#include "RenderPlan.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace Rendering
{
class RenderActorRegistry
{
public:
    void clear();

    [[nodiscard]] bool bind(
        BaseEntity& entity,
        const LdtkVisualScene& visualScene,
        const std::string& instanceId);

    [[nodiscard]] const std::vector<RenderActor>& actors() const;
    [[nodiscard]] std::size_t size() const;

private:
    std::vector<RenderActor> m_actors;
};
}

#pragma once

#include "RenderPlan.hpp"

#include <cstddef>
#include <vector>

namespace MapRender
{
using RenderNodeId = std::size_t;

struct RenderNode
{
    DrawCommand command;
    float depthY = 0.0f;
    int level = 0;
    std::size_t stableOrder = 0;
};

[[nodiscard]] bool renderNodeDrawsBefore(const RenderNode& lhs, const RenderNode& rhs);

class RenderGraph
{
public:
    RenderNodeId addNode(RenderNode node);
    [[nodiscard]] RenderNode& node(RenderNodeId id);
    [[nodiscard]] const RenderNode& node(RenderNodeId id) const;

    [[nodiscard]] bool addDependency(RenderNodeId before, RenderNodeId after);

    [[nodiscard]] std::vector<DrawCommand> resolve() const;
    [[nodiscard]] std::size_t size() const;

private:
    [[nodiscard]] bool hasPath(RenderNodeId start, RenderNodeId destination) const;

    std::vector<RenderNode> m_nodes;
    std::vector<std::vector<RenderNodeId>> m_edges;
};
}

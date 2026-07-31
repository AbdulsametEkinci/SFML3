#include "RenderGraph.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <utility>

namespace
{
int nodeKindPriority(MapRender::DrawCommandKind kind)
{
    switch (kind)
    {
    case MapRender::DrawCommandKind::Occluder:
        return 0;
    case MapRender::DrawCommandKind::Tile:
        return 1;
    case MapRender::DrawCommandKind::Entity:
        return 2;
    }

    return 0;
}
}

namespace MapRender
{
bool renderNodeDrawsBefore(const RenderNode& lhs, const RenderNode& rhs)
{
    // Screen-space depth is global. Elevation only resolves equal depth values.
    if (lhs.depthY != rhs.depthY)
    {
        return lhs.depthY < rhs.depthY;
    }

    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    const int lhsKind = nodeKindPriority(lhs.command.kind);
    const int rhsKind = nodeKindPriority(rhs.command.kind);
    if (lhsKind != rhsKind)
    {
        return lhsKind < rhsKind;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

RenderNodeId RenderGraph::addNode(RenderNode node)
{
    const RenderNodeId id = m_nodes.size();
    m_nodes.push_back(std::move(node));
    m_edges.emplace_back();
    return id;
}

RenderNode& RenderGraph::node(RenderNodeId id)
{
    if (id >= m_nodes.size())
    {
        throw std::out_of_range("RenderGraph::node");
    }
    return m_nodes[id];
}

const RenderNode& RenderGraph::node(RenderNodeId id) const
{
    if (id >= m_nodes.size())
    {
        throw std::out_of_range("RenderGraph::node");
    }
    return m_nodes[id];
}

bool RenderGraph::addDependency(RenderNodeId before, RenderNodeId after)
{
    if (before >= m_nodes.size() || after >= m_nodes.size() || before == after)
    {
        return false;
    }

    std::vector<RenderNodeId>& outgoing = m_edges[before];
    if (std::find(outgoing.begin(), outgoing.end(), after) != outgoing.end())
    {
        return true;
    }

    if (hasPath(after, before))
    {
        return false;
    }

    outgoing.push_back(after);
    return true;
}

std::vector<DrawCommand> RenderGraph::resolve() const
{
    std::vector<std::size_t> indegrees(m_nodes.size(), 0);
    for (const std::vector<RenderNodeId>& outgoing : m_edges)
    {
        for (const RenderNodeId after : outgoing)
        {
            ++indegrees[after];
        }
    }

    const auto lowerPriority =
        [this](RenderNodeId lhs, RenderNodeId rhs)
    {
        return renderNodeDrawsBefore(m_nodes[rhs], m_nodes[lhs]);
    };
    std::priority_queue<RenderNodeId, std::vector<RenderNodeId>, decltype(lowerPriority)> ready(lowerPriority);

    for (RenderNodeId id = 0; id < m_nodes.size(); ++id)
    {
        if (indegrees[id] == 0)
        {
            ready.push(id);
        }
    }

    std::vector<DrawCommand> commands;
    commands.reserve(m_nodes.size());

    while (!ready.empty())
    {
        const RenderNodeId current = ready.top();
        ready.pop();
        commands.push_back(m_nodes[current].command);

        for (const RenderNodeId after : m_edges[current])
        {
            if (indegrees[after] > 0 && --indegrees[after] == 0)
            {
                ready.push(after);
            }
        }
    }

    if (commands.size() != m_nodes.size())
    {
        throw std::logic_error("RenderGraph contains a dependency cycle");
    }

    return commands;
}

std::size_t RenderGraph::size() const
{
    return m_nodes.size();
}

bool RenderGraph::hasPath(RenderNodeId start, RenderNodeId destination) const
{
    std::vector<bool> visited(m_nodes.size(), false);
    std::vector<RenderNodeId> pending{start};

    while (!pending.empty())
    {
        const RenderNodeId current = pending.back();
        pending.pop_back();
        if (current == destination)
        {
            return true;
        }

        if (visited[current])
        {
            continue;
        }
        visited[current] = true;

        for (const RenderNodeId next : m_edges[current])
        {
            if (!visited[next])
            {
                pending.push_back(next);
            }
        }
    }

    return false;
}
}

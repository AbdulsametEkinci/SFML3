#include "RenderPlanner.hpp"

#include "RenderGraph.hpp"
#include "RenderTilePartitioner.hpp"

#include <algorithm>
#include <cassert>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

namespace
{
struct OccluderNode
{
    MapRender::RenderNodeId nodeId = 0;
    const OccluderGroup* group = nullptr;
};

struct ActorNode
{
    MapRender::RenderNodeId nodeId = 0;
    MapRender::EntityRenderConstraint constraint;
};

void assertCompleteTilePartition(
    const MapRuntime& map,
    const MapRender::RenderTileLayout& layout)
{
#ifndef NDEBUG
    std::set<const VisualTile*> partitionedTiles;
    for (const VisualTile* tile : layout.backgroundTiles)
    {
        assert(tile && partitionedTiles.insert(tile).second);
    }

    for (const auto& entry : layout.occluderTiles)
    {
        assert(entry.first);
        for (const VisualTile* tile : entry.second)
        {
            assert(tile && partitionedTiles.insert(tile).second);
        }
    }

    std::size_t expectedTileCount = 0;
    for (const TerrainLevel& level : map.levels)
    {
        expectedTileCount += level.visualTiles.size();
    }
    assert(partitionedTiles.size() == expectedTileCount);
#else
    (void)map;
    (void)layout;
#endif
}

bool occluderDrawsBefore(const OccluderGroup& lhs, const OccluderGroup& rhs)
{
    if (lhs.sourceLevel != rhs.sourceLevel)
    {
        return lhs.sourceLevel < rhs.sourceLevel;
    }

    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    if (lhs.targetLevel != rhs.targetLevel)
    {
        return lhs.targetLevel < rhs.targetLevel;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

bool occluderDrawsBeforeActor(const OccluderGroup& group, const MapRender::RenderNode& actor)
{
    if (group.sourceLevel <= actor.level)
    {
        return true;
    }

    if (group.sourceLevel == actor.level + 1)
    {
        return group.sortY <= actor.depthY;
    }

    return false;
}

MapRender::RenderNode makeOccluderNode(const OccluderGroup& group, std::size_t stableOrder)
{
    MapRender::RenderNode node;
    node.command.kind = MapRender::DrawCommandKind::Occluder;
    node.command.occluder = &group;
    node.depthY = group.sortY;
    node.level = group.targetLevel;
    node.stableOrder = stableOrder;
    return node;
}

MapRender::RenderNode makeActorNode(const MapRender::RenderActor& actor, std::size_t stableOrder)
{
    MapRender::RenderNode node;
    node.command.kind = MapRender::DrawCommandKind::Entity;
    node.command.entity = actor.entity;
    node.depthY = actor.sortY;
    node.level = actor.level;
    node.stableOrder = stableOrder;
    return node;
}

std::vector<OccluderNode> addOrderedOccluders(
    MapRender::RenderGraph& graph,
    const MapRuntime& map,
    const MapRender::RenderTileLayout& tileLayout,
    std::size_t& stableOrder)
{
    std::vector<const OccluderGroup*> orderedGroups;
    orderedGroups.reserve(map.occluderGroups.size());
    for (const OccluderGroup& group : map.occluderGroups)
    {
        const auto tiles = tileLayout.occluderTiles.find(&group);
        if (tiles != tileLayout.occluderTiles.end() && !tiles->second.empty())
        {
            orderedGroups.push_back(&group);
        }
    }

    std::stable_sort(
        orderedGroups.begin(),
        orderedGroups.end(),
        [](const OccluderGroup* lhs, const OccluderGroup* rhs)
        {
            return occluderDrawsBefore(*lhs, *rhs);
        });

    std::vector<OccluderNode> nodes;
    nodes.reserve(orderedGroups.size());
    for (const OccluderGroup* group : orderedGroups)
    {
        nodes.push_back({graph.addNode(makeOccluderNode(*group, stableOrder++)), group});
    }

    for (std::size_t index = 1; index < nodes.size(); ++index)
    {
        if (!graph.addDependency(nodes[index - 1].nodeId, nodes[index].nodeId))
        {
            throw std::logic_error("Invalid occluder hierarchy");
        }
    }

    return nodes;
}

std::vector<ActorNode> addActors(
    MapRender::RenderGraph& graph,
    const std::vector<MapRender::RenderActor>& actors,
    std::map<const BaseEntity*, MapRender::RenderNodeId>& actorNodeIds,
    std::size_t& stableOrder)
{
    std::vector<ActorNode> nodes;
    nodes.reserve(actors.size());

    for (const MapRender::RenderActor& actor : actors)
    {
        if (!actor.entity || actorNodeIds.find(actor.entity) != actorNodeIds.end())
        {
            continue;
        }

        const MapRender::RenderNodeId nodeId = graph.addNode(makeActorNode(actor, stableOrder++));
        actorNodeIds.emplace(actor.entity, nodeId);
        nodes.push_back({nodeId, actor.constraint});
    }

    return nodes;
}

std::size_t findActorBand(
    const MapRender::RenderNode& actor,
    const std::vector<OccluderNode>& orderedOccluders)
{
    for (std::size_t index = 0; index < orderedOccluders.size(); ++index)
    {
        if (!occluderDrawsBeforeActor(*orderedOccluders[index].group, actor))
        {
            return index;
        }
    }

    return orderedOccluders.size();
}

void addActorTerrainDependencies(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const std::vector<OccluderNode>& orderedOccluders)
{
    for (const ActorNode& actor : actors)
    {
        const std::size_t band = findActorBand(graph.node(actor.nodeId), orderedOccluders);
        if (band > 0 && !graph.addDependency(orderedOccluders[band - 1].nodeId, actor.nodeId))
        {
            throw std::logic_error("Invalid actor terrain lower bound");
        }

        if (band < orderedOccluders.size() &&
            !graph.addDependency(actor.nodeId, orderedOccluders[band].nodeId))
        {
            throw std::logic_error("Invalid actor terrain upper bound");
        }
    }
}

void addActorConstraints(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const std::map<const BaseEntity*, MapRender::RenderNodeId>& actorNodeIds)
{
    for (const ActorNode& actor : actors)
    {
        if (actor.constraint.kind == MapRender::EntityRenderConstraintKind::None ||
            !actor.constraint.anchor)
        {
            continue;
        }

        const auto anchor = actorNodeIds.find(actor.constraint.anchor);
        if (anchor == actorNodeIds.end())
        {
            continue;
        }

        const bool added = actor.constraint.kind == MapRender::EntityRenderConstraintKind::BeforeEntity
            ? graph.addDependency(actor.nodeId, anchor->second)
            : graph.addDependency(anchor->second, actor.nodeId);
        if (!added)
        {
            throw std::logic_error("Entity render constraint conflicts with terrain order");
        }
    }
}
}

namespace MapRender
{
RenderPlan RenderPlanner::build(const RenderScene& scene) const
{
    const RenderTilePartitioner tilePartitioner;
    RenderTileLayout tileLayout = tilePartitioner.partition(scene.map);
    assertCompleteTilePartition(scene.map, tileLayout);

    RenderGraph graph;
    std::size_t stableOrder = 0;
    const std::vector<OccluderNode> occluders =
        addOrderedOccluders(graph, scene.map, tileLayout, stableOrder);

    std::map<const BaseEntity*, RenderNodeId> actorNodeIds;
    const std::vector<ActorNode> actors =
        addActors(graph, scene.actors, actorNodeIds, stableOrder);

    addActorTerrainDependencies(graph, actors, occluders);
    addActorConstraints(graph, actors, actorNodeIds);

    std::vector<DrawCommand> commands = graph.resolve();
    assert(commands.size() == graph.size());

    return RenderPlan(
        std::move(tileLayout.backgroundTiles),
        std::move(commands),
        std::move(tileLayout.occluderTiles));
}
}

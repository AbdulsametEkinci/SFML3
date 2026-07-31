#include "RenderPlanner.hpp"

#include "GeometryUtils.hpp"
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
    sf::FloatRect visualBounds;
    std::size_t terrainBand = 0;
    bool participatesInAutomaticDepth = true;
};

using ActorIndices = std::map<const BaseEntity*, std::size_t>;
using TraversalTilesByRamp = std::map<RampId, std::vector<const VisualTile*>>;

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

TraversalTilesByRamp detachActiveTraversalTiles(
    MapRender::RenderTileLayout& layout,
    const std::vector<MapRender::RenderActor>& actors)
{
    std::set<RampId> activeRampIds;
    for (const MapRender::RenderActor& actor : actors)
    {
        if (actor.constraint.traversalRampId)
        {
            activeRampIds.insert(*actor.constraint.traversalRampId);
        }
    }

    TraversalTilesByRamp detachedTiles;
    const auto detachFrom = [&activeRampIds, &detachedTiles](std::vector<const VisualTile*>& tiles)
    {
        tiles.erase(
            std::remove_if(
                tiles.begin(),
                tiles.end(),
                [&activeRampIds, &detachedTiles](const VisualTile* tile)
                {
                    if (!tile || !tile->traversalRampId ||
                        activeRampIds.find(*tile->traversalRampId) == activeRampIds.end())
                    {
                        return false;
                    }

                    detachedTiles[*tile->traversalRampId].push_back(tile);
                    return true;
                }),
            tiles.end());
    };

    detachFrom(layout.backgroundTiles);
    for (auto& entry : layout.occluderTiles)
    {
        detachFrom(entry.second);
    }

    for (auto& entry : detachedTiles)
    {
        std::stable_sort(
            entry.second.begin(),
            entry.second.end(),
            [](const VisualTile* lhs, const VisualTile* rhs)
            {
                return lhs->stableOrder < rhs->stableOrder;
            });
    }

    return detachedTiles;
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

MapRender::RenderNode makeTileNode(const VisualTile& tile, std::size_t stableOrder)
{
    MapRender::RenderNode node;
    node.command.kind = MapRender::DrawCommandKind::Tile;
    node.command.tile = &tile;
    node.depthY = tile.position.y + static_cast<float>(tile.textureRect.size.y);
    node.level = tile.levelIndex;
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
    ActorIndices& actorIndices,
    std::size_t& stableOrder)
{
    std::vector<ActorNode> nodes;
    nodes.reserve(actors.size());

    for (const MapRender::RenderActor& actor : actors)
    {
        if (!actor.entity || actorIndices.find(actor.entity) != actorIndices.end())
        {
            continue;
        }

        const MapRender::RenderNodeId nodeId = graph.addNode(makeActorNode(actor, stableOrder++));
        actorIndices.emplace(actor.entity, nodes.size());
        nodes.push_back(
            {
                nodeId,
                actor.constraint,
                actor.entity->getWorldVisualRect(),
                0,
                actor.participatesInAutomaticDepth,
            });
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

std::size_t resolveActorTerrainBand(
    std::size_t actorIndex,
    std::vector<ActorNode>& actors,
    const ActorIndices& actorIndices,
    std::vector<int>& visitStates)
{
    if (visitStates[actorIndex] == 2)
    {
        return actors[actorIndex].terrainBand;
    }
    if (visitStates[actorIndex] == 1)
    {
        throw std::logic_error("Entity terrain-band constraints contain a cycle");
    }

    visitStates[actorIndex] = 1;
    ActorNode& actor = actors[actorIndex];
    if (actor.constraint.kind == MapRender::EntityRenderConstraintKind::AfterEntityInSameTerrainBand &&
        actor.constraint.anchor)
    {
        const auto anchor = actorIndices.find(actor.constraint.anchor);
        if (anchor != actorIndices.end())
        {
            actor.terrainBand = resolveActorTerrainBand(anchor->second, actors, actorIndices, visitStates);
        }
    }

    visitStates[actorIndex] = 2;
    return actor.terrainBand;
}

void assignActorTerrainBands(
    const MapRender::RenderGraph& graph,
    std::vector<ActorNode>& actors,
    const ActorIndices& actorIndices,
    const std::vector<OccluderNode>& orderedOccluders)
{
    for (ActorNode& actor : actors)
    {
        actor.terrainBand = findActorBand(graph.node(actor.nodeId), orderedOccluders);
    }

    std::vector<int> visitStates(actors.size(), 0);
    for (std::size_t index = 0; index < actors.size(); ++index)
    {
        resolveActorTerrainBand(index, actors, actorIndices, visitStates);
    }
}

void addActorTerrainLowerBounds(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const std::vector<OccluderNode>& orderedOccluders)
{
    for (const ActorNode& actor : actors)
    {
        if (actor.terrainBand > 0 &&
            !graph.addDependency(orderedOccluders[actor.terrainBand - 1].nodeId, actor.nodeId))
        {
            throw std::logic_error("Invalid actor terrain lower bound");
        }
    }
}

void addActorConstraints(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const ActorIndices& actorIndices)
{
    for (const ActorNode& actor : actors)
    {
        if (actor.constraint.kind == MapRender::EntityRenderConstraintKind::None ||
            !actor.constraint.anchor)
        {
            continue;
        }

        const auto anchor = actorIndices.find(actor.constraint.anchor);
        if (anchor == actorIndices.end())
        {
            continue;
        }

        const MapRender::RenderNodeId anchorNodeId = actors[anchor->second].nodeId;
        const bool added = actor.constraint.kind == MapRender::EntityRenderConstraintKind::BeforeEntity
            ? graph.addDependency(actor.nodeId, anchorNodeId)
            : graph.addDependency(anchorNodeId, actor.nodeId);
        if (!added)
        {
            throw std::logic_error("Entity render constraint conflicts with terrain order");
        }
    }
}

void addOverlappingActorDepthDependencies(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors)
{
    for (std::size_t lhsIndex = 0; lhsIndex < actors.size(); ++lhsIndex)
    {
        for (std::size_t rhsIndex = lhsIndex + 1; rhsIndex < actors.size(); ++rhsIndex)
        {
            const ActorNode& lhs = actors[lhsIndex];
            const ActorNode& rhs = actors[rhsIndex];
            if (!lhs.participatesInAutomaticDepth || !rhs.participatesInAutomaticDepth ||
                !GeometryUtils::rectsOverlap(lhs.visualBounds, rhs.visualBounds))
            {
                continue;
            }

            const bool lhsBeforeRhs = MapRender::renderNodeDrawsBefore(
                graph.node(lhs.nodeId),
                graph.node(rhs.nodeId));
            const MapRender::RenderNodeId before = lhsBeforeRhs ? lhs.nodeId : rhs.nodeId;
            const MapRender::RenderNodeId after = lhsBeforeRhs ? rhs.nodeId : lhs.nodeId;

            // Explicit traversal constraints take precedence over ordinary depth.
            (void)graph.addDependency(before, after);
        }
    }
}

void addTraversalTileDependencies(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const ActorIndices& actorIndices,
    const std::vector<OccluderNode>& orderedOccluders,
    const TraversalTilesByRamp& traversalTiles,
    std::size_t& stableOrder)
{
    std::map<RampId, std::vector<MapRender::RenderNodeId>> tileNodes;
    for (const auto& entry : traversalTiles)
    {
        std::vector<MapRender::RenderNodeId>& nodes = tileNodes[entry.first];
        nodes.reserve(entry.second.size());
        for (const VisualTile* tile : entry.second)
        {
            if (tile)
            {
                nodes.push_back(graph.addNode(makeTileNode(*tile, stableOrder++)));
            }
        }

        for (std::size_t index = 1; index < nodes.size(); ++index)
        {
            if (!graph.addDependency(nodes[index - 1], nodes[index]))
            {
                throw std::logic_error("Invalid traversal tile order");
            }
        }
    }

    for (const ActorNode& actor : actors)
    {
        if (!actor.constraint.traversalRampId)
        {
            continue;
        }

        const auto nodes = tileNodes.find(*actor.constraint.traversalRampId);
        if (nodes == tileNodes.end() || nodes->second.empty())
        {
            continue;
        }

        const MapRender::RenderNodeId firstTile = nodes->second.front();
        const MapRender::RenderNodeId lastTile = nodes->second.back();
        if (actor.terrainBand > 0 &&
            !graph.addDependency(orderedOccluders[actor.terrainBand - 1].nodeId, firstTile))
        {
            throw std::logic_error("Invalid traversal tile terrain lower bound");
        }

        if (actor.constraint.anchor)
        {
            const auto anchor = actorIndices.find(actor.constraint.anchor);
            if (anchor != actorIndices.end() &&
                !graph.addDependency(actors[anchor->second].nodeId, firstTile))
            {
                throw std::logic_error("Traversal tile conflicts with ramp anchor");
            }
        }

        if (!graph.addDependency(lastTile, actor.nodeId))
        {
            throw std::logic_error("Traversal tile conflicts with traversing actor");
        }
    }
}

void addActorTerrainUpperBounds(
    MapRender::RenderGraph& graph,
    const std::vector<ActorNode>& actors,
    const std::vector<OccluderNode>& orderedOccluders)
{
    for (const ActorNode& actor : actors)
    {
        if (actor.terrainBand >= orderedOccluders.size())
        {
            continue;
        }

        // An overlapping actor on supported terrain can require this actor to move
        // forward one or more bands. Keep that promotion local by dropping only the
        // conflicting upper bound; terrain hierarchy and every other actor stay fixed.
        (void)graph.addDependency(actor.nodeId, orderedOccluders[actor.terrainBand].nodeId);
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
    const TraversalTilesByRamp traversalTiles = detachActiveTraversalTiles(tileLayout, scene.actors);

    RenderGraph graph;
    std::size_t stableOrder = 0;
    const std::vector<OccluderNode> occluders =
        addOrderedOccluders(graph, scene.map, tileLayout, stableOrder);

    ActorIndices actorIndices;
    std::vector<ActorNode> actors = addActors(graph, scene.actors, actorIndices, stableOrder);

    assignActorTerrainBands(graph, actors, actorIndices, occluders);
    addActorTerrainLowerBounds(graph, actors, occluders);
    addActorConstraints(graph, actors, actorIndices);
    addTraversalTileDependencies(
        graph,
        actors,
        actorIndices,
        occluders,
        traversalTiles,
        stableOrder);
    addOverlappingActorDepthDependencies(graph, actors);
    addActorTerrainUpperBounds(graph, actors, occluders);

    std::vector<DrawCommand> commands = graph.resolve();
    assert(commands.size() == graph.size());

    return RenderPlan(
        std::move(tileLayout.backgroundTiles),
        std::move(commands),
        std::move(tileLayout.occluderTiles));
}
}

#include "RenderOrderComposer.hpp"

#include "EntityPackageResolver.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <utility>

namespace
{
struct ActorRef
{
    const MapRender::RenderActor* actor = nullptr;
    std::size_t stableOrder = 0;
};

enum class ContentKind
{
    Package,
    Actor
};

struct ContentItem
{
    ContentKind kind = ContentKind::Package;
    float depthY = 0.0f;
    std::size_t stableOrder = 0;
    MapRender::TerrainPackageNodeIndex packageIndex = 0;
    ActorRef actor;
};

bool contentDrawsBefore(const ContentItem& lhs, const ContentItem& rhs)
{
    if (lhs.depthY != rhs.depthY)
    {
        return lhs.depthY < rhs.depthY;
    }
    if (lhs.kind != rhs.kind)
    {
        return lhs.kind == ContentKind::Package;
    }
    return lhs.stableOrder < rhs.stableOrder;
}

class CompositionContext
{
public:
    CompositionContext(
        const MapRender::TerrainPackageLayout& packageLayout,
        const std::vector<MapRender::RenderActor>& actors,
        int gridSize,
        const MapRender::TraversalTilesByRamp& traversalTiles)
        : m_packageLayout(packageLayout),
          m_actorsByPackage(packageLayout.nodes.size()),
          m_traversalTiles(traversalTiles)
    {
        assignActors(actors, gridSize);
        std::size_t traversalTileCount = 0;
        for (const auto& entry : traversalTiles)
        {
            traversalTileCount += entry.second.size();
        }
        m_commands.reserve(packageLayout.nodes.size() + actors.size() + traversalTileCount);
    }

    [[nodiscard]] std::vector<MapRender::DrawCommand> compose()
    {
        std::set<int> planeLevels;
        for (const auto& entry : m_packageLayout.rootsByTargetLevel)
        {
            planeLevels.insert(entry.first);
        }
        for (const auto& entry : m_orphanActorsByLevel)
        {
            planeLevels.insert(entry.first);
        }

        static const std::vector<MapRender::TerrainPackageNodeIndex> noPackages;
        static const std::vector<ActorRef> noActors;
        for (const int level : planeLevels)
        {
            const auto packages = m_packageLayout.rootsByTargetLevel.find(level);
            const auto actors = m_orphanActorsByLevel.find(level);
            emitPlane(
                packages != m_packageLayout.rootsByTargetLevel.end() ? packages->second : noPackages,
                actors != m_orphanActorsByLevel.end() ? actors->second : noActors);
        }

        return std::move(m_commands);
    }

private:
    void assignActors(const std::vector<MapRender::RenderActor>& actors, int gridSize)
    {
        const MapRender::EntityPackageResolver packageResolver;
        std::set<const BaseEntity*> sceneEntities;
        std::set<const BaseEntity*> assignedEntities;

        for (const MapRender::RenderActor& actor : actors)
        {
            if (actor.entity)
            {
                sceneEntities.insert(actor.entity);
            }
        }

        std::set<const BaseEntity*> groupedActors;
        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            const MapRender::RenderActor& actor = actors[index];
            if (!actor.entity || !actor.renderAfter || actor.renderAfter == actor.entity ||
                sceneEntities.find(actor.renderAfter) == sceneEntities.end() ||
                !groupedActors.insert(actor.entity).second)
            {
                continue;
            }

            m_traversalActorsByAnchor[actor.renderAfter].push_back({&actor, index});
            m_relocatedTraversalAnchors.insert(actor.renderAfter);
        }

        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            const MapRender::RenderActor& actor = actors[index];
            if (!actor.entity || !assignedEntities.insert(actor.entity).second)
            {
                continue;
            }

            const ActorRef actorRef{&actor, index};
            if (m_relocatedTraversalAnchors.find(actor.entity) !=
                m_relocatedTraversalAnchors.end())
            {
                continue;
            }

            if (actor.renderAfter)
            {
                const auto group = m_traversalActorsByAnchor.find(actor.renderAfter);
                if (group != m_traversalActorsByAnchor.end() &&
                    group->second.front().actor != &actor)
                {
                    continue;
                }
            }

            const auto owner = packageResolver.resolve(actor, m_packageLayout, gridSize);
            if (owner)
            {
                m_actorsByPackage[*owner].push_back(actorRef);
            }
            else
            {
                m_orphanActorsByLevel[actor.level].push_back(actorRef);
            }
        }
    }

    void emitPlane(
        const std::vector<MapRender::TerrainPackageNodeIndex>& packageIndices,
        const std::vector<ActorRef>& actors)
    {
        std::vector<ContentItem> content;
        content.reserve(packageIndices.size() + actors.size());

        for (const MapRender::TerrainPackageNodeIndex packageIndex : packageIndices)
        {
            const MapRender::TerrainPackageNode& node = m_packageLayout.nodes[packageIndex];
            content.push_back(
                {
                    ContentKind::Package,
                    node.package->sortY,
                    node.package->stableOrder,
                    packageIndex,
                    {},
                });
        }

        for (const ActorRef& actor : actors)
        {
            content.push_back(
                {
                    ContentKind::Actor,
                    actor.actor->sortPosition.y,
                    actor.stableOrder,
                    0,
                    actor,
                });
        }

        std::stable_sort(content.begin(), content.end(), contentDrawsBefore);
        for (const ContentItem& item : content)
        {
            if (item.kind == ContentKind::Package)
            {
                emitPackage(item.packageIndex);
            }
            else
            {
                emitActor(item.actor);
            }
        }
    }

    void emitActor(const ActorRef& actor)
    {
        if (actor.actor->renderAfter)
        {
            const auto traversalGroup =
                m_traversalActorsByAnchor.find(actor.actor->renderAfter);
            if (traversalGroup != m_traversalActorsByAnchor.end() &&
                traversalGroup->second.front().actor == actor.actor)
            {
                emitTraversalGroup(*actor.actor->renderAfter, traversalGroup->second);
                return;
            }
        }

        emitEntity(*actor.actor->entity);
    }

    void emitEntity(const BaseEntity& entity)
    {
        if (!m_emittedEntities.insert(&entity).second)
        {
            return;
        }

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::Entity;
        command.entity = &entity;
        m_commands.push_back(command);
    }

    void emitTraversalGroup(
        const BaseEntity& anchor,
        std::vector<ActorRef>& actors)
    {
        emitEntity(anchor);

        std::stable_sort(
            actors.begin(),
            actors.end(),
            [](const ActorRef& lhs, const ActorRef& rhs)
            {
                if (lhs.actor->sortPosition.y != rhs.actor->sortPosition.y)
                {
                    return lhs.actor->sortPosition.y < rhs.actor->sortPosition.y;
                }
                return lhs.stableOrder < rhs.stableOrder;
            });

        for (const ActorRef& traversingActor : actors)
        {
            emitEntity(*traversingActor.actor->entity);
        }

        for (const ActorRef& traversingActor : actors)
        {
            if (!traversingActor.actor->traversalRampId ||
                !m_emittedTraversalTiles.insert(
                    *traversingActor.actor->traversalRampId).second)
            {
                continue;
            }

            const auto tiles = m_traversalTiles.find(
                *traversingActor.actor->traversalRampId);
            if (tiles == m_traversalTiles.end())
            {
                continue;
            }

            for (const VisualTile* tile : tiles->second)
            {
                if (!tile)
                {
                    continue;
                }

                MapRender::DrawCommand tileCommand;
                tileCommand.kind = MapRender::DrawCommandKind::Tile;
                tileCommand.tile = tile;
                m_commands.push_back(tileCommand);
            }
        }
    }

    void emitPackage(MapRender::TerrainPackageNodeIndex packageIndex)
    {
        const MapRender::TerrainPackageNode& node = m_packageLayout.nodes[packageIndex];

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::Occluder;
        command.occluder = node.package;
        m_commands.push_back(command);

        emitPlane(node.children, m_actorsByPackage[packageIndex]);
    }

    const MapRender::TerrainPackageLayout& m_packageLayout;
    std::vector<std::vector<ActorRef>> m_actorsByPackage;
    std::map<int, std::vector<ActorRef>> m_orphanActorsByLevel;
    std::map<const BaseEntity*, std::vector<ActorRef>> m_traversalActorsByAnchor;
    std::set<const BaseEntity*> m_relocatedTraversalAnchors;
    const MapRender::TraversalTilesByRamp& m_traversalTiles;
    std::set<const BaseEntity*> m_emittedEntities;
    std::set<RampId> m_emittedTraversalTiles;
    std::vector<MapRender::DrawCommand> m_commands;
};
}

namespace MapRender
{
std::vector<DrawCommand> RenderOrderComposer::compose(
    const TerrainPackageLayout& packageLayout,
    const std::vector<RenderActor>& actors,
    int gridSize,
    const TraversalTilesByRamp& traversalTiles) const
{
    return CompositionContext(packageLayout, actors, gridSize, traversalTiles).compose();
}
}

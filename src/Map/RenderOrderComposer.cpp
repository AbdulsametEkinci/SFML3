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
        int gridSize)
        : m_packageLayout(packageLayout),
          m_actorsByPackage(packageLayout.nodes.size())
    {
        assignActors(actors, gridSize);
        m_commands.reserve(packageLayout.nodes.size() + actors.size());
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
        std::set<const BaseEntity*> assignedEntities;

        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            const MapRender::RenderActor& actor = actors[index];
            if (!actor.entity || !assignedEntities.insert(actor.entity).second)
            {
                continue;
            }

            const ActorRef actorRef{&actor, index};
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
                MapRender::DrawCommand command;
                command.kind = MapRender::DrawCommandKind::Entity;
                command.entity = item.actor.actor->entity;
                m_commands.push_back(command);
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
    std::vector<MapRender::DrawCommand> m_commands;
};
}

namespace MapRender
{
std::vector<DrawCommand> RenderOrderComposer::compose(
    const TerrainPackageLayout& packageLayout,
    const std::vector<RenderActor>& actors,
    int gridSize) const
{
    return CompositionContext(packageLayout, actors, gridSize).compose();
}
}

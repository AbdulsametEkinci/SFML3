#include "RenderOrderComposer.hpp"

#include "EntityPackageResolver.hpp"

#include <algorithm>
#include <cassert>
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
        const MapRender::TraversalForegroundPackages& foregroundPackages)
        : m_packageLayout(packageLayout),
          m_actorsByPackage(packageLayout.nodes.size()),
          m_foregroundPackages(foregroundPackages)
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

        emitDeferredPackages();
        assert(m_emittedPackages.size() == m_packageLayout.nodes.size());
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

        std::set<const BaseEntity*> controlledAnchors;
        for (const MapRender::RenderActor& actor : actors)
        {
            if (!actor.entity || !actor.renderAfter || actor.renderAfter == actor.entity ||
                sceneEntities.find(actor.renderAfter) == sceneEntities.end())
            {
                continue;
            }

            m_traversalAnchorByActor.emplace(actor.entity, actor.renderAfter);
            controlledAnchors.insert(actor.renderAfter);

            if (!actor.traversalRampId)
            {
                continue;
            }

            const auto foregroundPackage = m_foregroundPackages.find(*actor.traversalRampId);
            if (foregroundPackage == m_foregroundPackages.end() ||
                foregroundPackage->second >= m_packageLayout.nodes.size())
            {
                continue;
            }

            m_packageDependencies[foregroundPackage->second].insert(actor.entity);
            m_packagesAfterActor[actor.entity].push_back(foregroundPackage->second);
        }

        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            const MapRender::RenderActor& actor = actors[index];
            if (!actor.entity || !assignedEntities.insert(actor.entity).second)
            {
                continue;
            }

            const ActorRef actorRef{&actor, index};
            if (controlledAnchors.find(actor.entity) != controlledAnchors.end())
            {
                m_controlledAnchors.emplace(actor.entity, actorRef);
                continue;
            }

            if (m_traversalAnchorByActor.find(actor.entity) != m_traversalAnchorByActor.end())
            {
                m_orphanActorsByLevel[actor.level].push_back(actorRef);
                continue;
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
        if (!actor.actor || !actor.actor->entity)
        {
            return;
        }

        const auto traversalAnchor = m_traversalAnchorByActor.find(actor.actor->entity);
        if (traversalAnchor != m_traversalAnchorByActor.end())
        {
            const auto anchor = m_controlledAnchors.find(traversalAnchor->second);
            if (anchor != m_controlledAnchors.end())
            {
                emitActorCommand(anchor->second);
            }
        }

        if (emitActorCommand(actor))
        {
            releaseDeferredPackagesFor(*actor.actor->entity);
        }
    }

    bool emitActorCommand(const ActorRef& actor)
    {
        if (!actor.actor || !actor.actor->entity ||
            !m_emittedEntities.insert(actor.actor->entity).second)
        {
            return false;
        }

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::Entity;
        command.entity = actor.actor->entity;
        m_commands.push_back(command);
        return true;
    }

    void emitPackage(MapRender::TerrainPackageNodeIndex packageIndex)
    {
        if (packageIndex >= m_packageLayout.nodes.size() ||
            m_emittedPackages.find(packageIndex) != m_emittedPackages.end())
        {
            return;
        }

        if (!packageDependenciesSatisfied(packageIndex))
        {
            m_deferredPackages.insert(packageIndex);
            return;
        }

        const MapRender::TerrainPackageNode& node = m_packageLayout.nodes[packageIndex];
        m_deferredPackages.erase(packageIndex);
        m_emittedPackages.insert(packageIndex);

        MapRender::DrawCommand command;
        command.kind = MapRender::DrawCommandKind::Occluder;
        command.occluder = node.package;
        m_commands.push_back(command);

        emitPlane(node.children, m_actorsByPackage[packageIndex]);
    }

    [[nodiscard]] bool packageDependenciesSatisfied(
        MapRender::TerrainPackageNodeIndex packageIndex) const
    {
        const auto dependencies = m_packageDependencies.find(packageIndex);
        if (dependencies == m_packageDependencies.end())
        {
            return true;
        }

        return std::all_of(
            dependencies->second.begin(),
            dependencies->second.end(),
            [this](const BaseEntity* entity)
            {
                return m_emittedEntities.find(entity) != m_emittedEntities.end();
            });
    }

    void releaseDeferredPackagesFor(const BaseEntity& actor)
    {
        const auto packages = m_packagesAfterActor.find(&actor);
        if (packages == m_packagesAfterActor.end())
        {
            return;
        }

        for (const MapRender::TerrainPackageNodeIndex packageIndex : packages->second)
        {
            if (m_deferredPackages.find(packageIndex) != m_deferredPackages.end() &&
                packageDependenciesSatisfied(packageIndex))
            {
                emitPackage(packageIndex);
            }
        }
    }

    void emitDeferredPackages()
    {
        while (!m_deferredPackages.empty())
        {
            const std::vector<MapRender::TerrainPackageNodeIndex> pending(
                m_deferredPackages.begin(),
                m_deferredPackages.end());
            const std::size_t emittedBefore = m_emittedPackages.size();
            for (const MapRender::TerrainPackageNodeIndex packageIndex : pending)
            {
                emitPackage(packageIndex);
            }

            if (m_emittedPackages.size() == emittedBefore)
            {
                break;
            }
        }
        assert(m_deferredPackages.empty());
    }

    const MapRender::TerrainPackageLayout& m_packageLayout;
    std::vector<std::vector<ActorRef>> m_actorsByPackage;
    std::map<int, std::vector<ActorRef>> m_orphanActorsByLevel;
    std::map<const BaseEntity*, const BaseEntity*> m_traversalAnchorByActor;
    std::map<const BaseEntity*, ActorRef> m_controlledAnchors;
    std::map<MapRender::TerrainPackageNodeIndex, std::set<const BaseEntity*>> m_packageDependencies;
    std::map<const BaseEntity*, std::vector<MapRender::TerrainPackageNodeIndex>> m_packagesAfterActor;
    const MapRender::TraversalForegroundPackages& m_foregroundPackages;
    std::set<const BaseEntity*> m_emittedEntities;
    std::set<MapRender::TerrainPackageNodeIndex> m_emittedPackages;
    std::set<MapRender::TerrainPackageNodeIndex> m_deferredPackages;
    std::vector<MapRender::DrawCommand> m_commands;
};
}

namespace MapRender
{
std::vector<DrawCommand> RenderOrderComposer::compose(
    const TerrainPackageLayout& packageLayout,
    const std::vector<RenderActor>& actors,
    int gridSize,
    const TraversalForegroundPackages& foregroundPackages) const
{
    return CompositionContext(packageLayout, actors, gridSize, foregroundPackages).compose();
}
}

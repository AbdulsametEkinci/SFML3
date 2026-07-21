#include "RenderCommandBuilder.hpp"

#include <algorithm>
#include <map>
#include <optional>

namespace MapRender
{
RenderCommandBuilder::RenderCommandBuilder(const RenderOrderPolicy& orderPolicy)
    : m_orderPolicy(orderPolicy)
{
}

std::vector<DrawCommand> RenderCommandBuilder::build(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<const BaseEntity*>& sceneEntities,
    const std::vector<DynamicDrawActor>& dynamicActors,
    const PackageEntityOwners& packageEntityOwners) const
{
    std::vector<DrawCommand> commands;
    commands.reserve(packages.size() + sceneEntities.size() + dynamicActors.size());

    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::Package;
        command.orderBand = DrawOrderBand::Package;
        command.sortY = package->sortY;
        command.level = package->targetLevel;
        command.orderGroup = package->stableOrder;
        command.stableOrder = package->stableOrder;
        command.package = package;
        commands.push_back(command);
    }

    std::map<const BaseEntity*, std::size_t> sceneCommandOrders;
    std::size_t staticOrder = 0;
    for (const BaseEntity* entity : sceneEntities)
    {
        if (!entity)
        {
            continue;
        }

        if (packageEntityOwners.find(entity) != packageEntityOwners.end())
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::SceneEntity;
        command.orderBand = DrawOrderBand::SceneEntity;
        command.sortY = entity->getSortY();
        command.level = entity->getCurrentLevel();
        command.orderGroup = staticOrder;
        command.stableOrder = staticOrder;
        command.sceneEntity = entity;
        sceneCommandOrders.emplace(entity, staticOrder);
        commands.push_back(command);
        ++staticOrder;
    }

    for (const DynamicDrawActor& actor : dynamicActors)
    {
        if (!actor.entity)
        {
            continue;
        }

        if (packageEntityOwners.find(actor.entity) != packageEntityOwners.end())
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::DynamicEntity;
        command.orderBand = DrawOrderBand::DynamicEntity;
        command.sortY = actor.sortY;
        command.level = actor.level;
        command.orderGroup = actor.stableOrder;
        command.stableOrder = actor.stableOrder;
        command.dynamicEntity = actor.entity;

        std::optional<DrawCommand> anchoredCommand;
        const auto anchorOrder = sceneCommandOrders.find(actor.drawAfter);
        if (actor.drawAfter && anchorOrder != sceneCommandOrders.end())
        {
            DrawCommand candidate = command;
            candidate.orderBand = DrawOrderBand::SceneEntity;
            candidate.level = actor.drawAfter->getCurrentLevel();
            candidate.sortY = actor.drawAfter->getSortY();
            candidate.orderGroup = anchorOrder->second;
            candidate.orderWithinGroup = 1;
            anchoredCommand = candidate;
        }

        if (actor.drawAfterPackage &&
            std::find(packages.begin(), packages.end(), actor.drawAfterPackage) != packages.end())
        {
            DrawCommand candidate = command;
            candidate.orderBand = DrawOrderBand::Package;
            candidate.level = actor.drawAfterPackage->targetLevel;
            candidate.sortY = actor.drawAfterPackage->sortY;
            candidate.orderGroup = actor.drawAfterPackage->stableOrder;
            candidate.orderWithinGroup = 1;

            if (!anchoredCommand || m_orderPolicy.drawCommandDrawsBefore(*anchoredCommand, candidate))
            {
                anchoredCommand = candidate;
            }
        }

        if (anchoredCommand)
        {
            command = *anchoredCommand;
        }

        commands.push_back(command);
    }

    std::sort(
        commands.begin(),
        commands.end(),
        [this](const DrawCommand& lhs, const DrawCommand& rhs)
        {
            return m_orderPolicy.drawCommandDrawsBefore(lhs, rhs);
        });
    return commands;
}
}

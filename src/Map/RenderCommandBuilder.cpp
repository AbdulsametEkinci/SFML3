#include "RenderCommandBuilder.hpp"

#include <algorithm>

namespace MapRender
{
RenderCommandBuilder::RenderCommandBuilder(const RenderOrderPolicy& orderPolicy)
    : m_orderPolicy(orderPolicy)
{
}

std::vector<DrawCommand> RenderCommandBuilder::build(
    const std::vector<const OccluderGroup*>& packages,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    const std::vector<DynamicDrawActor>& dynamicActors,
    const PackageEntityOwners& packageEntityOwners) const
{
    std::vector<DrawCommand> commands;
    commands.reserve(packages.size() + staticEntities.size() + dynamicActors.size());

    for (const OccluderGroup* package : packages)
    {
        if (!package)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::Package;
        command.sortY = package->sortY;
        command.level = package->targetLevel;
        command.stableOrder = package->stableOrder;
        command.package = package;
        commands.push_back(command);
    }

    std::size_t staticOrder = 0;
    for (const std::unique_ptr<StaticEntity>& entity : staticEntities)
    {
        if (!entity)
        {
            continue;
        }

        if (packageEntityOwners.find(entity.get()) != packageEntityOwners.end())
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::StaticEntity;
        command.sortY = entity->getSortY();
        command.level = entity->getCurrentLevel();
        command.stableOrder = staticOrder++;
        command.staticEntity = entity.get();
        commands.push_back(command);
    }

    for (const DynamicDrawActor& actor : dynamicActors)
    {
        if (!actor.entity)
        {
            continue;
        }

        DrawCommand command;
        command.kind = DrawCommandKind::DynamicEntity;
        command.sortY = actor.sortY;
        command.level = actor.level;
        command.stableOrder = actor.stableOrder;
        command.dynamicEntity = actor.entity;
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

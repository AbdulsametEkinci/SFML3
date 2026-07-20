#include "RenderPlan.hpp"

#include <utility>

namespace MapRender
{
RenderPlan::RenderPlan(
    PackageTileOwners tileOwners,
    std::vector<DrawCommand> commands,
    PackageDrawCommandsByPackage packageCommands)
    : m_tileOwners(std::move(tileOwners)),
      m_commands(std::move(commands)),
      m_packageCommands(std::move(packageCommands))
{
}

const std::vector<DrawCommand>& RenderPlan::commands() const
{
    return m_commands;
}

bool RenderPlan::ownsTile(const VisualTile& tile) const
{
    return m_tileOwners.find(&tile) != m_tileOwners.end();
}

const std::vector<PackageDrawCommand>& RenderPlan::packageCommandsFor(const OccluderGroup& package) const
{
    static const std::vector<PackageDrawCommand> emptyCommands;

    const auto found = m_packageCommands.find(&package);
    return found != m_packageCommands.end() ? found->second : emptyCommands;
}
}

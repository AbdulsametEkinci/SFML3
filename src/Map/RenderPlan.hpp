#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"
#include "../Entity/StaticEntity.hpp"

#include <cstddef>
#include <map>
#include <memory>
#include <vector>

namespace MapRender
{
enum class DrawCommandKind
{
    Package,
    StaticEntity,
    DynamicEntity
};

struct DynamicDrawActor
{
    const BaseEntity* entity = nullptr;
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::Package;
    float sortY = 0.0f;
    int level = 0;
    std::size_t stableOrder = 0;
    const OccluderGroup* package = nullptr;
    const StaticEntity* staticEntity = nullptr;
    const BaseEntity* dynamicEntity = nullptr;
};

enum class PackageDrawCommandKind
{
    Tile,
    StaticEntity
};

struct PackageDrawCommand
{
    PackageDrawCommandKind kind = PackageDrawCommandKind::Tile;
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    const VisualTile* tile = nullptr;
    const StaticEntity* staticEntity = nullptr;
};

using PackageTileOwners = std::map<const VisualTile*, const OccluderGroup*>;
using PackageEntityOwners = std::map<const StaticEntity*, const OccluderGroup*>;
using PackageDrawCommandsByPackage = std::map<const OccluderGroup*, std::vector<PackageDrawCommand>>;

class RenderPlan
{
public:
    RenderPlan() = default;
    RenderPlan(
        PackageTileOwners tileOwners,
        std::vector<DrawCommand> commands,
        PackageDrawCommandsByPackage packageCommands);

    [[nodiscard]] const std::vector<DrawCommand>& commands() const;
    [[nodiscard]] bool ownsTile(const VisualTile& tile) const;
    [[nodiscard]] const std::vector<PackageDrawCommand>& packageCommandsFor(const OccluderGroup& package) const;

private:
    PackageTileOwners m_tileOwners;
    std::vector<DrawCommand> m_commands;
    PackageDrawCommandsByPackage m_packageCommands;
};
}

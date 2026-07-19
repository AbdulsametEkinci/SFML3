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

class RenderPlan
{
public:
    [[nodiscard]] static RenderPlan build(
        const MapRuntime& map,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        const std::vector<DynamicDrawActor>& dynamicActors,
        int contextLevel);

    [[nodiscard]] const std::vector<DrawCommand>& commands() const;
    [[nodiscard]] bool ownsTile(const VisualTile& tile) const;
    [[nodiscard]] std::vector<PackageDrawCommand> packageCommandsFor(
        const OccluderGroup& package,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities) const;

private:
    [[nodiscard]] bool packageOwnsTile(const OccluderGroup& package, const VisualTile& tile) const;

    PackageTileOwners m_tileOwners;
    PackageEntityOwners m_entityOwners;
    std::vector<DrawCommand> m_commands;
};
}

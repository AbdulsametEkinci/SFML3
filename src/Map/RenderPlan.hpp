#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"

#include <cstddef>
#include <map>
#include <memory>
#include <vector>

namespace MapRender
{
enum class DrawCommandKind
{
    Package,
    SceneEntity,
    DynamicEntity
};

enum class DrawOrderBand
{
    Package,
    SceneEntity,
    DynamicEntity
};

enum class DynamicRenderConstraintKind
{
    None,
    BeforeEntity,
    AfterEntity
};

struct DynamicRenderConstraint
{
    DynamicRenderConstraintKind kind = DynamicRenderConstraintKind::None;
    const BaseEntity* anchor = nullptr;

    [[nodiscard]] static DynamicRenderConstraint none()
    {
        return {};
    }

    [[nodiscard]] static DynamicRenderConstraint before(const BaseEntity* anchorEntity)
    {
        return {anchorEntity ? DynamicRenderConstraintKind::BeforeEntity : DynamicRenderConstraintKind::None, anchorEntity};
    }

    [[nodiscard]] static DynamicRenderConstraint after(const BaseEntity* anchorEntity)
    {
        return {anchorEntity ? DynamicRenderConstraintKind::AfterEntity : DynamicRenderConstraintKind::None, anchorEntity};
    }
};

struct DynamicDrawActor
{
    const BaseEntity* entity = nullptr;
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    DynamicRenderConstraint renderConstraint;
};

struct TileRenderOverride
{
    int level = 0;
    GridPos cell;
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::Package;
    DrawOrderBand orderBand = DrawOrderBand::Package;
    float sortY = 0.0f;
    int level = 0;
    std::size_t orderGroup = 0;
    int orderWithinGroup = 0;
    std::size_t stableOrder = 0;
    const OccluderGroup* package = nullptr;
    const BaseEntity* sceneEntity = nullptr;
    const BaseEntity* dynamicEntity = nullptr;
};

enum class PackageDrawCommandKind
{
    Tile,
    SceneEntity
};

struct PackageDrawCommand
{
    PackageDrawCommandKind kind = PackageDrawCommandKind::Tile;
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    const VisualTile* tile = nullptr;
    const BaseEntity* sceneEntity = nullptr;
};

using PackageTileOwners = std::map<const VisualTile*, const OccluderGroup*>;
using PackageEntityOwners = std::map<const BaseEntity*, const OccluderGroup*>;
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

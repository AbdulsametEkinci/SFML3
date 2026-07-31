#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"

#include <vector>

namespace MapRender
{
enum class EntityRenderConstraintKind
{
    None,
    BeforeEntity,
    AfterEntity,
    AfterEntityInSameTerrainBand
};

struct EntityRenderConstraint
{
    EntityRenderConstraintKind kind = EntityRenderConstraintKind::None;
    const BaseEntity* anchor = nullptr;

    [[nodiscard]] static EntityRenderConstraint none()
    {
        return {};
    }

    [[nodiscard]] static EntityRenderConstraint before(const BaseEntity* anchorEntity)
    {
        return {anchorEntity ? EntityRenderConstraintKind::BeforeEntity : EntityRenderConstraintKind::None, anchorEntity};
    }

    [[nodiscard]] static EntityRenderConstraint after(const BaseEntity* anchorEntity)
    {
        return {anchorEntity ? EntityRenderConstraintKind::AfterEntity : EntityRenderConstraintKind::None, anchorEntity};
    }

    [[nodiscard]] static EntityRenderConstraint afterInSameTerrainBand(const BaseEntity* anchorEntity)
    {
        return {
            anchorEntity ? EntityRenderConstraintKind::AfterEntityInSameTerrainBand
                         : EntityRenderConstraintKind::None,
            anchorEntity,
        };
    }
};

struct RenderActor
{
    const BaseEntity* entity = nullptr;
    int level = 0;
    float sortY = 0.0f;
    EntityRenderConstraint constraint;
};

struct RenderScene
{
    const MapRuntime& map;
    const std::vector<RenderActor>& actors;
};
}

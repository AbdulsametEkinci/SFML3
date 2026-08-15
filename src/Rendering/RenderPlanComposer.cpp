#include "RenderPlanComposer.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace
{
struct ContentItem
{
    enum class Kind
    {
        Band,
        Actor
    };

    Kind kind = Kind::Band;
    float depthY = 0.0f;
    std::size_t stableOrder = 0;
    Rendering::WallBandId band = 0;
    const Rendering::EntityRenderPart* entityPart = nullptr;
};

bool drawsBefore(const ContentItem& lhs, const ContentItem& rhs)
{
    if (lhs.depthY != rhs.depthY)
    {
        return lhs.depthY < rhs.depthY;
    }
    if (lhs.kind != rhs.kind)
    {
        // At the exact wall offset, the entity is already in front of the wall.
        return lhs.kind == ContentItem::Kind::Band;
    }
    return lhs.stableOrder < rhs.stableOrder;
}

class CompositionContext
{
public:
    CompositionContext(
        const Rendering::TerrainSortLayout& layout,
        const Rendering::TerrainVisualPartition& partition,
        const Rendering::RenderPartPlacementResult& placements)
        : m_layout(layout),
          m_partition(partition)
    {
        m_plan.unresolvedActors = placements.unresolvedActors;
        for (const Rendering::RenderPartPlanePlacement& placement : placements.placements)
        {
            if (!placement.part.actor.entity || !placement.part.actor.visual)
            {
                continue;
            }

            if (placement.planeOwner)
            {
                m_partsByOwner[*placement.planeOwner].push_back(placement.part);
            }
            else
            {
                m_rootParts.push_back(placement.part);
            }
        }
    }

    Rendering::FrameRenderPlan compose()
    {
        for (const Rendering::VisualTile* tile : m_partition.baseTiles)
        {
            m_plan.commands.push_back(
                {Rendering::DrawCommandKind::Tile, tile, {}});
        }

        if (const Rendering::TerrainSortPlane* root = m_layout.findRootPlane())
        {
            emitPlane(*root);
        }

        // Invalid visual data remains visible during authoring.
        for (const Rendering::VisualTile* tile : m_partition.unassignedTiles)
        {
            m_plan.commands.push_back(
                {Rendering::DrawCommandKind::Tile, tile, {}});
        }
        return std::move(m_plan);
    }

private:
    void emitPlane(const Rendering::TerrainSortPlane& plane)
    {
        const auto& planeParts = partsFor(plane);
        std::vector<ContentItem> content;
        content.reserve(plane.bands.size() + planeParts.size());

        for (Rendering::WallBandId bandId : plane.bands)
        {
            const Rendering::WallBand* band = m_layout.findBand(bandId);
            if (!band)
            {
                continue;
            }
            content.push_back(
                {
                    ContentItem::Kind::Band,
                    band->boundary.y,
                    band->id,
                    band->id,
                    nullptr,
                });
        }

        for (const Rendering::EntityRenderPart& part : planeParts)
        {
            content.push_back(
                {
                    ContentItem::Kind::Actor,
                    part.sortPoint.y,
                    part.actor.stableOrder,
                    0,
                    &part,
                });
        }

        std::stable_sort(content.begin(), content.end(), drawsBefore);
        for (const ContentItem& item : content)
        {
            if (item.kind == ContentItem::Kind::Actor)
            {
                emitEntityPart(*item.entityPart);
            }
            else
            {
                emitBand(item.band);
            }
        }
    }

    void emitEntityPart(const Rendering::EntityRenderPart& part)
    {
        m_plan.commands.push_back(
            {Rendering::DrawCommandKind::Entity, nullptr, part});
    }

    void emitBand(Rendering::WallBandId bandId)
    {
        const auto visuals = m_partition.tilesByBand.find(bandId);
        if (visuals != m_partition.tilesByBand.end())
        {
            emitTiles(visuals->second.wallTiles);
            emitTiles(visuals->second.intGridTiles);
        }

        if (const Rendering::TerrainSortPlane* inner =
                m_layout.findPlaneOwnedBy(bandId))
        {
            emitPlane(*inner);
        }
    }

    void emitTiles(const std::vector<const Rendering::VisualTile*>& tiles)
    {
        for (const Rendering::VisualTile* tile : tiles)
        {
            m_plan.commands.push_back(
                {Rendering::DrawCommandKind::Tile, tile, {}});
        }
    }

    const std::vector<Rendering::EntityRenderPart>& partsFor(
        const Rendering::TerrainSortPlane& plane) const
    {
        if (!plane.owner)
        {
            return m_rootParts;
        }

        const auto found = m_partsByOwner.find(*plane.owner);
        return found != m_partsByOwner.end() ? found->second : m_noParts;
    }

    const Rendering::TerrainSortLayout& m_layout;
    const Rendering::TerrainVisualPartition& m_partition;
    std::vector<Rendering::EntityRenderPart> m_rootParts;
    std::map<Rendering::WallBandId, std::vector<Rendering::EntityRenderPart>> m_partsByOwner;
    std::vector<Rendering::EntityRenderPart> m_noParts;
    Rendering::FrameRenderPlan m_plan;
};
}

namespace Rendering
{
FrameRenderPlan RenderPlanComposer::compose(
    const TerrainSortLayout& layout,
    const TerrainVisualPartition& partition,
    const RenderPartPlacementResult& parts) const
{
    return CompositionContext(layout, partition, parts).compose();
}
}

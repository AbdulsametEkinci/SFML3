#pragma once

#include "../Map/MapRuntime.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace Rendering
{
using WallBandId = std::size_t;

// A wall offset is a global horizontal sorting boundary. Actual wall cells may
// occupy only parts of the row, but entity placement compares against the full
// line from leftX to rightX.
struct HorizontalSortBoundary
{
    float leftX = 0.0f;
    float rightX = 0.0f;
    float y = 0.0f;
};

// One slot between two consecutive wall offsets. bandsBefore is the insertion
// index for an entity whose standing point lies in this interval.
struct TerrainDepthSlot
{
    float topY = 0.0f;
    float bottomY = 0.0f;
    std::size_t bandsBefore = 0;
};

struct WallBand
{
    WallBandId id = 0;
    int sourceLevel = 0;
    int targetLevel = 0;
    int wallRow = 0;
    HorizontalSortBoundary boundary;

    // Every wall cell on this row belongs to the same band. Horizontal
    // continuity is deliberately irrelevant.
    std::vector<GridPos> wallCells;

    // Non-wall IntGrid cells accumulated after the previous wall row and
    // before this wall row. Non-wall cells on this wall row start the next
    // band's accumulation.
    std::vector<GridPos> intGridCells;

    std::optional<WallBandId> parent;
    std::vector<WallBandId> children;
};

// Entities on `level` are inserted into one of these planes. The root plane is
// owned by no band; an upper-level plane is owned by the wall band supporting it.
struct TerrainSortPlane
{
    int level = 0;
    std::optional<WallBandId> owner;
    std::vector<WallBandId> bands;
    std::vector<TerrainDepthSlot> depthSlots;
};

struct TerrainCellRef
{
    int level = 0;
    GridPos cell;
};

struct TerrainSortLayout
{
    int baseLevel = 0;
    std::vector<GridPos> baseCells;
    std::vector<WallBand> wallBands;
    std::vector<TerrainSortPlane> planes;

    // Non-empty upper-level cells without wall support are kept explicit. The
    // renderer must not silently lose them; map validation can report them.
    std::vector<TerrainCellRef> unsupportedCells;

    // A band above the base level must stand on a band from the level below.
    // Invalid/floating bands remain explicit instead of entering a wrong plane.
    std::vector<WallBandId> unattachedBands;

    [[nodiscard]] const WallBand* findBand(WallBandId id) const;
    [[nodiscard]] const TerrainSortPlane* findRootPlane() const;
    [[nodiscard]] const TerrainSortPlane* findPlaneOwnedBy(WallBandId owner) const;
};

class TerrainSortLayoutBuilder
{
public:
    [[nodiscard]] TerrainSortLayout build(const MapRuntime& map) const;
};
}

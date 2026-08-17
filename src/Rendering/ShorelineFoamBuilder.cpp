#include "ShorelineFoamBuilder.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace
{
constexpr int foamStampRadius = 1;
constexpr int foamStampDiameter = foamStampRadius * 2 + 1;
constexpr int foamFrameStride = 192;
constexpr int foamFrameCount = 16;
constexpr float foamSecondsPerFrame = 0.1f;

const TerrainLevel* findLevel(const MapRuntime& map, int index)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [index](const TerrainLevel& level)
        {
            return level.index == index;
        });
    return found != map.levels.end() ? &*found : nullptr;
}

bool startsWith(const std::string& value, const std::string& prefix)
{
    return value.size() >= prefix.size() &&
           std::equal(prefix.begin(), prefix.end(), value.begin());
}

bool isWaterWall(const TerrainCell& cell)
{
    return startsWith(cell.identifier, "wallOnWater");
}

bool isHillGround(const TerrainCell& cell)
{
    return cell.identifier == "hillGround";
}

std::size_t cellIndex(int x, int y, int width)
{
    return static_cast<std::size_t>(y * width + x);
}

void markCell(
    std::vector<bool>& mask,
    int width,
    int height,
    int x,
    int y)
{
    if (x >= 0 && x < width && y >= 0 && y < height)
    {
        mask[cellIndex(x, y, width)] = true;
    }
}

struct ShorelineMasks
{
    std::vector<bool> land;
    std::vector<bool> ground;
    std::vector<bool> wallGroup;
    std::vector<bool> wallGroupBoundary;
};

ShorelineMasks buildShorelineMasks(
    const TerrainLevel& base,
    const TerrainLevel* upper)
{
    const std::size_t cellCount =
        static_cast<std::size_t>(base.width * base.height);
    ShorelineMasks masks{
        std::vector<bool>(cellCount, false),
        std::vector<bool>(cellCount, false),
        std::vector<bool>(cellCount, false),
        std::vector<bool>(cellCount, false),
    };

    for (int y = 0; y < base.height; ++y)
    {
        for (int x = 0; x < base.width; ++x)
        {
            if (base.at(x, y).role == CellRole::Walkable)
            {
                markCell(masks.land, base.width, base.height, x, y);
                markCell(masks.ground, base.width, base.height, x, y);
            }
        }
    }

    if (!upper)
    {
        return masks;
    }

    const int sharedWidth = std::min(base.width, upper->width);
    const int sharedHeight = std::min(base.height, upper->height);
    for (int y = 0; y < sharedHeight; ++y)
    {
        for (int x = 0; x < sharedWidth; ++x)
        {
            if (!isWaterWall(upper->at(x, y)))
            {
                continue;
            }

            // A wallOnWater cell is the bottom of one shoreline column.
            markCell(masks.land, base.width, base.height, x, y);
            markCell(masks.wallGroup, base.width, base.height, x, y);

            std::vector<int> hillRows;
            for (int groupY = y - 1;
                 groupY >= 0 && isHillGround(upper->at(x, groupY));
                 --groupY)
            {
                hillRows.push_back(groupY);
                markCell(
                    masks.land,
                    base.width,
                    base.height,
                    x,
                    groupY);
            }

            // The final/top-most hillGround closes the wall group but is not
            // part of the wall itself. All hillGround cells below that bound
            // retain wall-group behavior.
            for (std::size_t index = 0;
                 index + 1 < hillRows.size();
                 ++index)
            {
                markCell(
                    masks.wallGroup,
                    base.width,
                    base.height,
                    x,
                    hillRows[index]);
            }
            if (!hillRows.empty())
            {
                markCell(
                    masks.wallGroupBoundary,
                    base.width,
                    base.height,
                    x,
                    hillRows.back());
            }
        }
    }
    return masks;
}

bool isWaterEdge(
    const std::vector<bool>& land,
    int width,
    int height,
    int x,
    int y)
{
    constexpr std::array<sf::Vector2i, 4> neighbors{
        sf::Vector2i{-1, 0},
        sf::Vector2i{1, 0},
        sf::Vector2i{0, -1},
        sf::Vector2i{0, 1},
    };

    for (const sf::Vector2i direction : neighbors)
    {
        const int neighborX = x + direction.x;
        const int neighborY = y + direction.y;
        if (neighborX < 0 || neighborX >= width ||
            neighborY < 0 || neighborY >= height)
        {
            continue;
        }
        if (!land[cellIndex(neighborX, neighborY, width)])
        {
            return true;
        }
    }
    return false;
}
}

namespace Rendering
{
std::vector<ShorelineEdgeCell> ShorelineFoamBuilder::findEdgeCells(
    const MapRuntime& map) const
{
    std::vector<ShorelineEdgeCell> result;
    if (map.levels.empty())
    {
        return result;
    }

    const auto baseFound = std::min_element(
        map.levels.begin(),
        map.levels.end(),
        [](const TerrainLevel& lhs, const TerrainLevel& rhs)
        {
            return lhs.index < rhs.index;
        });
    const TerrainLevel& base = *baseFound;
    const TerrainLevel* upper = findLevel(map, base.index + 1);
    const ShorelineMasks masks = buildShorelineMasks(base, upper);

    for (int y = 0; y < base.height; ++y)
    {
        for (int x = 0; x < base.width; ++x)
        {
            const std::size_t index = cellIndex(x, y, base.width);
            if (!masks.land[index] ||
                !isWaterEdge(
                    masks.land,
                    base.width,
                    base.height,
                    x,
                    y))
            {
                continue;
            }

            // The top-most hillGround is only the wall-group bound. Foam on
            // the upper level requires both wall-group membership and an
            // exposed edge, so the bound itself is intentionally excluded.
            if (masks.wallGroupBoundary[index])
            {
                continue;
            }
            if (masks.wallGroup[index])
            {
                result.push_back(
                    {{x, y}, ShorelineEdgeKind::WallGroup});
            }
            else if (masks.ground[index])
            {
                result.push_back(
                    {{x, y}, ShorelineEdgeKind::Ground});
            }
        }
    }
    return result;
}

std::vector<TerrainTileVisual> ShorelineFoamBuilder::build(
    const MapRuntime& map,
    const ShorelineFoamPattern& pattern,
    std::size_t& stableOrder) const
{
    std::vector<TerrainTileVisual> result;
    if (map.levels.empty() || pattern.tilesetUid < 0 ||
        pattern.tileSize <= 0)
    {
        return result;
    }

    for (const ShorelineEdgeCell edge : findEdgeCells(map))
    {
        result.push_back(
            {
                pattern.renderLevel,
                pattern.tilesetUid,
                {
                    pattern.sourceOrigin,
                    {
                        pattern.tileSize * foamStampDiameter,
                        pattern.tileSize * foamStampDiameter,
                    },
                },
                pattern.layerOffset + sf::Vector2f{
                    static_cast<float>(
                        (edge.cell.x - foamStampRadius) *
                        pattern.tileSize),
                    static_cast<float>(
                        (edge.cell.y - foamStampRadius) *
                        pattern.tileSize),
                },
                false,
                stableOrder++,
                AnimationClipVisual{
                    pattern.tilesetUid,
                    foamFrameStride,
                    foamFrameCount,
                    foamSecondsPerFrame,
                },
            });
    }
    return result;
}
}

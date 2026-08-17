#include "RampRenderBuilder.hpp"

#include "../Map/LdtkEntitySemantics.hpp"

#include <algorithm>
#include <cmath>

namespace
{
bool containsPoint(
    const Rendering::TerrainTileVisual& tile,
    sf::Vector2f point)
{
    return point.x >= tile.position.x &&
           point.x < tile.position.x + tile.sourceRect.size.x &&
           point.y >= tile.position.y &&
           point.y < tile.position.y + tile.sourceRect.size.y;
}

const Rendering::TerrainTileVisual* findUpperWall(
    const Rendering::RenderScene& scene,
    int upperLevel,
    const Rendering::EntityPartCommand& upperPart)
{
    const sf::Vector2f size{
        static_cast<float>(upperPart.sourceRect.size.x) * upperPart.scale.x,
        static_cast<float>(upperPart.sourceRect.size.y) * upperPart.scale.y,
    };
    const sf::Vector2f center = upperPart.position + size * 0.5f;
    const auto found = std::find_if(
        scene.tiles.begin(),
        scene.tiles.end(),
        [upperLevel, center](const Rendering::TerrainTileVisual& tile)
        {
            return tile.wall && tile.level == upperLevel &&
                   containsPoint(tile, center);
        });
    return found != scene.tiles.end() ? &*found : nullptr;
}

}

namespace Rendering
{
std::optional<RampRenderDescription> RampRenderBuilder::build(
    const RenderScene& scene,
    const RenderActor& actor,
    const EntityVisual& visual) const
{
    if (!actor.entity ||
        !LdtkEntitySemantics::isRamp(visual.identifier) ||
        visual.sourceRect.size.x <= 0 || visual.sourceRect.size.y <= 0 ||
        visual.displaySize.x <= 0.0f || visual.displaySize.y <= 0.0f)
    {
        return std::nullopt;
    }

    const sf::Vector2f scale{
        visual.displaySize.x /
            static_cast<float>(visual.sourceRect.size.x),
        visual.displaySize.y /
            static_cast<float>(visual.sourceRect.size.y),
    };
    const sf::Vector2f pivotPixels{
        std::round(visual.pivot.x * visual.displaySize.x),
        std::round(visual.pivot.y * visual.displaySize.y),
    };
    const sf::Vector2f topLeft =
        actor.entity->getPosition() - pivotPixels;
    const int splitY = std::clamp(
        static_cast<int>(std::round(
            visual.pivot.y * visual.sourceRect.size.y)),
        1,
        visual.sourceRect.size.y - 1);

    const EntityPartCommand upper{
        visual.tilesetUid,
        {
            visual.sourceRect.position,
            {visual.sourceRect.size.x, splitY},
        },
        topLeft,
        scale,
    };
    const EntityPartCommand lower{
        visual.tilesetUid,
        {
            {
                visual.sourceRect.position.x,
                visual.sourceRect.position.y + splitY,
            },
            {
                visual.sourceRect.size.x,
                visual.sourceRect.size.y - splitY,
            },
        },
        {
            topLeft.x,
            topLeft.y + static_cast<float>(splitY) * scale.y,
        },
        scale,
    };

    RampRenderDescription result;
    result.baseLevel = actor.entity->getCurrentLevel();
    result.sortY = actor.entity->getPosition().y;
    result.stableOrder = visual.stableOrder;
    result.upperWall =
        findUpperWall(scene, result.baseLevel + 1, upper);

    if (result.upperWall)
    {
        result.bodyParts.push_back(lower);
        result.upperWallPart = upper;
    }
    else
    {
        // Without an upper wall the Ramp is one pivot-sorted entity. Keeping
        // both halves in one command lets other entities pass behind it.
        result.bodyParts.push_back(upper);
        result.bodyParts.push_back(lower);
    }
    return result;
}
}

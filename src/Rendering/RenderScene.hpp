#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Map/LdtkProjectSource.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Rendering
{
struct TilesetAsset
{
    int uid = -1;
    std::string identifier;
    std::string path;
    sf::Vector2i pixelSize;
};

struct AnimationClipVisual
{
    int tilesetUid = -1;
    int frameStride = 0;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};

struct DirectionalAnimationClipVisual
{
    Animation::FacingDirection direction =
        Animation::FacingDirection::Right;
    AnimationClipVisual clip;
    bool flipHorizontally = false;
};

struct EntityAnimationVisual
{
    AnimationClipVisual idle;
    std::optional<AnimationClipVisual> moving;
    std::optional<AnimationClipVisual> attacking;
    std::vector<DirectionalAnimationClipVisual> directionalAttacks;
};

struct TerrainTileVisual
{
    int level = 0;
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f position;
    bool wall = false;
    std::size_t stableOrder = 0;
    std::optional<AnimationClipVisual> animation;
};

struct EntityVisual
{
    std::string instanceId;
    EntityKind kind = EntityKind::Unknown;
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
    sf::IntRect partitionRect;
    std::size_t stableOrder = 0;
    EntityAnimationVisual animation;
};

struct OnRampTileGroup
{
    std::string rampInstanceId;
    std::vector<TerrainTileVisual> tiles;
};

struct RenderActor
{
    const BaseEntity* entity = nullptr;
    std::string instanceId;
};

struct RenderScene
{
    int pixelWidth = 0;
    int pixelHeight = 0;
    std::vector<TilesetAsset> tilesets;
    std::vector<TerrainTileVisual> tiles;
    std::vector<EntityVisual> entities;
    std::vector<RampGeometry> ramps;
    std::vector<OnRampTileGroup> onRampTileGroups;

    [[nodiscard]] const EntityVisual* findEntity(const std::string& instanceId) const;
    [[nodiscard]] const RampGeometry* findRamp(
        const std::string& instanceId) const;
    [[nodiscard]] const OnRampTileGroup* findOnRampTiles(
        const std::string& rampInstanceId) const;
};

class RenderSceneBuilder
{
public:
    [[nodiscard]] bool build(
        const LdtkProjectSource& source,
        const MapRuntime& map,
        RenderScene& outScene) const;
};
}

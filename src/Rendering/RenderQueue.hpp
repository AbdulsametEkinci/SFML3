#pragma once

#include "RenderScene.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../UI/EntityUiChild.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

namespace Rendering
{
enum class DrawCommandKind
{
    TerrainLayer,
    TerrainTile,
    EntityPart
};

enum class RampMaskMode
{
    None,
    Outside,
    Inside
};

struct EntityPartCommand
{
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f position;
    sf::Vector2f scale{1.0f, 1.0f};
    sf::Color color = sf::Color::White;
    float rotationDegrees = 0.0f;
    sf::Vector2f rotationPivot;
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::TerrainTile;
    const TerrainTileVisual* tile = nullptr;
    std::vector<EntityPartCommand> entityParts;
    const RenderRampGeometry* rampMask = nullptr;
    RampMaskMode rampMaskMode = RampMaskMode::None;
    int terrainLevel = 0;
};

struct RenderQueue
{
    std::vector<DrawCommand> commands;
    std::vector<EntityId> unresolvedActors;

    // UI children drawn after entity sprites, in the same depth layer.
    struct UiChildDrawItem
    {
        int level = 0;
        float sortY = 0.0f;
        std::size_t stableOrder = 0;
        const UI::EntityUiChild* child = nullptr;
        UI::EntityUiChildContext context;
    };
    std::vector<UiChildDrawItem> uiChildDraws;
};

class RenderQueueBuilder
{
public:
    [[nodiscard]] RenderQueue build(
        const RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot,
        const sf::FloatRect& visibleBounds) const;
};
}

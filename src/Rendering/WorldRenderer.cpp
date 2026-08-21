#include "WorldRenderer.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/StencilMode.hpp>

#include <algorithm>
#include <filesystem>
#include <cmath>
#include <iostream>
#include <set>
#include <utility>

namespace
{
constexpr std::size_t maximumRampMasks = 8;

using RampMaskBits =
    std::map<const Rendering::RenderRampGeometry*, unsigned int>;

sf::IntRect animatedTileSourceRect(
    const Rendering::TerrainTileVisual& tile,
    float animationTime)
{
    sf::IntRect result = tile.sourceRect;
    if (!tile.animation || tile.animation->frameCount <= 1 ||
        tile.animation->frameStride <= 0 ||
        tile.animation->secondsPerFrame <= 0.0f)
    {
        return result;
    }

    int frameIndex = static_cast<int>(std::floor(
        std::max(animationTime, 0.0f) /
        tile.animation->secondsPerFrame));
    frameIndex %= tile.animation->frameCount;
    result.position.x += frameIndex * tile.animation->frameStride;
    return result;
}

RampMaskBits prepareRampMasks(
    sf::RenderTarget& target,
    const Rendering::RenderQueue& queue)
{
    RampMaskBits result;
    for (const Rendering::DrawCommand& command : queue.commands)
    {
        if (!command.rampMask ||
            command.rampMask->renderOcclusionMask.size() < 3 ||
            result.find(command.rampMask) != result.end() ||
            result.size() >= maximumRampMasks)
        {
            continue;
        }

        const unsigned int bit = 1u << result.size();
        result.emplace(command.rampMask, bit);
    }

    if (result.empty())
    {
        return result;
    }

    target.clearStencil(sf::StencilValue{0u});
    for (const auto& [ramp, bit] : result)
    {
        sf::ConvexShape polygon(ramp->renderOcclusionMask.size());
        for (std::size_t index = 0;
             index < ramp->renderOcclusionMask.size();
             ++index)
        {
            polygon.setPoint(index, ramp->renderOcclusionMask[index]);
        }

        sf::RenderStates states;
        states.stencilMode = {
            sf::StencilComparison::Always,
            sf::StencilUpdateOperation::Replace,
            sf::StencilValue{bit},
            sf::StencilValue{bit},
            true,
        };
        target.draw(polygon, states);
    }
    return result;
}
}

namespace Rendering
{
bool WorldRenderer::initialize(RenderScene scene)
{
    m_scene = std::move(scene);
    m_textures.clear();

    std::set<int> requiredTilesets;
    for (const TerrainTileVisual& tile : m_scene.tiles)
    {
        requiredTilesets.insert(tile.tilesetUid);
    }
    for (const EntityVisual& entity : m_scene.entities)
    {
        requiredTilesets.insert(entity.animation.idle.tilesetUid);
        if (entity.animation.moving)
        {
            requiredTilesets.insert(entity.animation.moving->tilesetUid);
        }
        if (entity.animation.attacking)
        {
            requiredTilesets.insert(
                entity.animation.attacking->tilesetUid);
        }
        for (const DirectionalAnimationClipVisual& directional :
             entity.animation.directionalAttacks)
        {
            requiredTilesets.insert(directional.clip.tilesetUid);
        }
        for (const PawnJobAnimationClipVisual& variant :
             entity.animation.pawnIdleVariants)
        {
            requiredTilesets.insert(variant.clip.tilesetUid);
        }
    }
    for (const OnRampTileGroup& group : m_scene.onRampTileGroups)
    {
        for (const TerrainTileVisual& tile : group.tiles)
        {
            requiredTilesets.insert(tile.tilesetUid);
        }
    }
    for (const TilesetAsset& tileset : m_scene.tilesets)
    {
        if (requiredTilesets.find(tileset.uid) == requiredTilesets.end())
        {
            continue;
        }

        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromFile(std::filesystem::path(tileset.path)))
        {
            std::cerr << "[WorldRenderer] Texture could not be loaded: "
                      << tileset.path << "\n";
            return false;
        }
        m_textures[tileset.uid] = std::move(texture);
        requiredTilesets.erase(tileset.uid);
    }

    if (!requiredTilesets.empty())
    {
        std::cerr << "[WorldRenderer] Missing tileset uid="
                  << *requiredTilesets.begin() << "\n";
        return false;
    }
    return true;
}

void WorldRenderer::draw(
    sf::RenderTarget& target,
    const Presentation::RenderSnapshot& snapshot,
    float animationTime) const
{
    const RenderQueue queue = RenderQueueBuilder{}.build(m_scene, snapshot);
    const RampMaskBits rampMaskBits = prepareRampMasks(target, queue);
    const auto drawEntityPart =
        [this, &target, &rampMaskBits](
            const EntityPartCommand& part,
            const Rendering::RenderRampGeometry* rampMask,
            RampMaskMode maskMode)
    {
        const sf::Texture* texture = findTexture(part.tilesetUid);
        if (!texture || part.sourceRect.size.x <= 0 ||
            part.sourceRect.size.y <= 0)
        {
            return;
        }

        sf::Sprite sprite(*texture, part.sourceRect);
        sprite.setPosition(part.position);
        sprite.setScale(part.scale);
        sprite.setColor(part.color);

        if (!rampMask || maskMode == RampMaskMode::None)
        {
            target.draw(sprite);
            return;
        }

        const auto bit = rampMaskBits.find(rampMask);
        if (bit == rampMaskBits.end())
        {
            // If the target could not allocate this mask, keep the original
            // outside pass and suppress its replay to avoid double drawing.
            if (maskMode == RampMaskMode::Outside)
            {
                target.draw(sprite);
            }
            return;
        }

        const bool inside = maskMode == RampMaskMode::Inside;
        sf::RenderStates states;
        states.stencilMode = {
            sf::StencilComparison::Equal,
            sf::StencilUpdateOperation::Keep,
            sf::StencilValue{inside ? bit->second : 0u},
            sf::StencilValue{bit->second},
            false,
        };
        target.draw(sprite, states);
    };

    for (const DrawCommand& command : queue.commands)
    {
        if (command.kind == DrawCommandKind::TerrainTile && command.tile)
        {
            const sf::Texture* texture =
                findTexture(command.tile->tilesetUid);
            if (!texture)
            {
                continue;
            }

            sf::Sprite sprite(
                *texture,
                animatedTileSourceRect(*command.tile, animationTime));
            sprite.setPosition(command.tile->position);
            target.draw(sprite);
        }

        for (const EntityPartCommand& part : command.entityParts)
        {
            drawEntityPart(
                part,
                command.rampMask,
                command.rampMaskMode);
        }
    }
}

int WorldRenderer::pixelWidth() const
{
    return m_scene.pixelWidth;
}

int WorldRenderer::pixelHeight() const
{
    return m_scene.pixelHeight;
}

const RenderScene& WorldRenderer::scene() const
{
    return m_scene;
}

const sf::Texture* WorldRenderer::findTexture(int tilesetUid) const
{
    const auto found = m_textures.find(tilesetUid);
    return found != m_textures.end() ? found->second.get() : nullptr;
}
}

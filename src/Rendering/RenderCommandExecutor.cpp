#include "RenderCommandExecutor.hpp"

#include "AnimationSampling.hpp"
#include "WorldTextureStore.hpp"
#include "../UI/EntityUiChild.hpp"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/StencilMode.hpp>
#include <SFML/System/Angle.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace
{
bool sameRect(const sf::IntRect& lhs, const sf::IntRect& rhs)
{
    return lhs.position == rhs.position && lhs.size == rhs.size;
}

constexpr float terrainChunkWorldSize = 32.0f * 64.0f;
}

namespace Rendering
{
void RenderCommandExecutor::prepareTerrainBatches(
    const RenderScene& scene)
{
    m_terrainBatches.clear();
    using BatchKey = std::tuple<int, int, int, int>;
    std::map<BatchKey, std::size_t> batchByKey;
    for (const TerrainTileVisual& tile : scene.tiles)
    {
        // Level-0 wall-marked tiles are part of the base terrain in the
        // existing composer contract. Only upper-level walls participate in
        // entity depth sorting and therefore stay out of static chunks.
        if (tile.wall && tile.level > 0)
        {
            continue;
        }
        const int chunkX = static_cast<int>(std::floor(
            tile.position.x / terrainChunkWorldSize));
        const int chunkY = static_cast<int>(std::floor(
            tile.position.y / terrainChunkWorldSize));
        const BatchKey key{
            tile.level, chunkY, chunkX, tile.tilesetUid};
        const auto [found, inserted] = batchByKey.emplace(
            key, m_terrainBatches.size());
        if (inserted)
        {
            TerrainBatch batch;
            batch.level = tile.level;
            batch.tilesetUid = tile.tilesetUid;
            batch.worldBounds = {
                {
                    static_cast<float>(chunkX) * terrainChunkWorldSize,
                    static_cast<float>(chunkY) * terrainChunkWorldSize,
                },
                {terrainChunkWorldSize, terrainChunkWorldSize},
            };
            m_terrainBatches.push_back(std::move(batch));
        }
        appendTerrainTile(m_terrainBatches[found->second], tile);
    }

    if (!sf::VertexBuffer::isAvailable())
    {
        return;
    }

    for (TerrainBatch& batch : m_terrainBatches)
    {
        batch.vertexBuffer.setPrimitiveType(
            sf::PrimitiveType::Triangles);
        batch.vertexBuffer.setUsage(
            batch.animated
                ? sf::VertexBuffer::Usage::Dynamic
                : sf::VertexBuffer::Usage::Static);
        batch.vertexBufferReady =
            batch.vertexBuffer.create(batch.vertices.size()) &&
            batch.vertexBuffer.update(batch.vertices.data());
    }
}

void RenderCommandExecutor::appendTerrainTile(
    TerrainBatch& batch,
    const TerrainTileVisual& tile)
{
    const sf::IntRect sourceRect = tile.animation
                                       ? animationSourceRect(
                                             tile.sourceRect,
                                             *tile.animation,
                                             0.0f)
                                       : tile.sourceRect;
    const std::size_t tileIndex = batch.tiles.size();
    const std::size_t vertexIndex = batch.vertices.size();
    const sf::Vector2f size{
        static_cast<float>(sourceRect.size.x),
        static_cast<float>(sourceRect.size.y),
    };
    const sf::Vector2f bottomRight = tile.position + size;

    batch.tiles.push_back(&tile);
    batch.sampledSourceRects.push_back(sourceRect);
    batch.animated = batch.animated || tile.animation.has_value();
    batch.vertices.resize(vertexIndex + 6);
    batch.vertices[vertexIndex + 0] = {
        tile.position,
        sf::Color::White,
        {},
    };
    batch.vertices[vertexIndex + 1] = {
        {tile.position.x, bottomRight.y},
        sf::Color::White,
        {},
    };
    batch.vertices[vertexIndex + 2] = {
        bottomRight,
        sf::Color::White,
        {},
    };
    batch.vertices[vertexIndex + 3] = {
        tile.position,
        sf::Color::White,
        {},
    };
    batch.vertices[vertexIndex + 4] = {
        bottomRight,
        sf::Color::White,
        {},
    };
    batch.vertices[vertexIndex + 5] = {
        {bottomRight.x, tile.position.y},
        sf::Color::White,
        {},
    };
    updateTerrainTextureCoordinates(batch, tileIndex, sourceRect);
}

void RenderCommandExecutor::updateTerrainTextureCoordinates(
    TerrainBatch& batch,
    std::size_t tileIndex,
    const sf::IntRect& sourceRect)
{
    const std::size_t vertexIndex = tileIndex * 6;
    const sf::Vector2f textureTopLeft{
        static_cast<float>(sourceRect.position.x),
        static_cast<float>(sourceRect.position.y),
    };
    const sf::Vector2f textureBottomRight{
        static_cast<float>(sourceRect.position.x + sourceRect.size.x),
        static_cast<float>(sourceRect.position.y + sourceRect.size.y),
    };

    batch.vertices[vertexIndex + 0].texCoords = textureTopLeft;
    batch.vertices[vertexIndex + 1].texCoords = {
        textureTopLeft.x,
        textureBottomRight.y,
    };
    batch.vertices[vertexIndex + 2].texCoords = textureBottomRight;
    batch.vertices[vertexIndex + 3].texCoords = textureTopLeft;
    batch.vertices[vertexIndex + 4].texCoords = textureBottomRight;
    batch.vertices[vertexIndex + 5].texCoords = {
        textureBottomRight.x,
        textureTopLeft.y,
    };
}

void RenderCommandExecutor::drawTerrainBatch(
    sf::RenderTarget& target,
    TerrainBatch& batch,
    const WorldTextureStore& textures,
    float animationTime) const
{
    const sf::Texture* texture = textures.find(batch.tilesetUid);
    if (!texture)
    {
        return;
    }

    bool animationChanged = false;
    if (batch.animated)
    {
        for (std::size_t index = 0; index < batch.tiles.size(); ++index)
        {
            const TerrainTileVisual& tile = *batch.tiles[index];
            if (!tile.animation)
            {
                continue;
            }

            const sf::IntRect sourceRect = animationSourceRect(
                tile.sourceRect,
                *tile.animation,
                animationTime);
            if (sameRect(batch.sampledSourceRects[index], sourceRect))
            {
                continue;
            }

            batch.sampledSourceRects[index] = sourceRect;
            updateTerrainTextureCoordinates(batch, index, sourceRect);
            animationChanged = true;
        }
    }

    if (animationChanged && batch.vertexBufferReady &&
        !batch.vertexBuffer.update(batch.vertices.data()))
    {
        batch.vertexBufferReady = false;
    }

    const sf::RenderStates states{texture};
    if (batch.vertexBufferReady)
    {
        target.draw(batch.vertexBuffer, states);
    }
    else
    {
        target.draw(
            batch.vertices.data(),
            batch.vertices.size(),
            sf::PrimitiveType::Triangles,
            states);
    }
}

void RenderCommandExecutor::draw(
    sf::RenderTarget& target,
    const RenderQueue& queue,
    const RenderScene& scene,
    const WorldTextureStore& textures,
    const RampMaskBits& rampMaskBits,
    const sf::FloatRect& visibleBounds,
    float animationTime) const
{
    const auto drawEntityPart =
        [&target, &textures, &rampMaskBits](
            const EntityPartCommand& part,
            const RenderRampGeometry* rampMask,
            RampMaskMode maskMode)
    {
        const sf::Texture* texture = textures.find(part.tilesetUid);
        if (!texture || part.sourceRect.size.x <= 0 ||
            part.sourceRect.size.y <= 0)
        {
            return;
        }

        sf::Sprite sprite(*texture, part.sourceRect);
        sprite.setPosition(part.position);
        sprite.setScale(part.scale);
        sprite.setColor(part.color);

        sf::RenderStates states;
        if (part.rotationDegrees != 0.0f)
        {
            states.transform.rotate(
                sf::degrees(part.rotationDegrees),
                part.rotationPivot);
        }

        if (!rampMask || maskMode == RampMaskMode::None)
        {
            target.draw(sprite, states);
            return;
        }

        const auto bit = rampMaskBits.find(rampMask);
        if (bit == rampMaskBits.end())
        {
            // Preserve a single ordinary lower-plane draw when the target
            // cannot represent another mask; suppress the upper replay.
            if (maskMode == RampMaskMode::Outside)
            {
                target.draw(sprite, states);
            }
            return;
        }

        const bool inside = maskMode == RampMaskMode::Inside;
        states.stencilMode = {
            sf::StencilComparison::Equal,
            sf::StencilUpdateOperation::Keep,
            sf::StencilValue{inside ? bit->second : 0u},
            sf::StencilValue{bit->second},
            false,
        };
        target.draw(sprite, states);
    };

    for (std::size_t commandIndex = 0;
         commandIndex < queue.commands.size();)
    {
        const DrawCommand& command = queue.commands[commandIndex];
        if (command.kind == DrawCommandKind::TerrainLayer)
        {
            for (TerrainBatch& batch : m_terrainBatches)
            {
                if (batch.level == command.terrainLevel &&
                    batch.worldBounds.findIntersection(visibleBounds))
                {
                    drawTerrainBatch(
                        target,
                        batch,
                        textures,
                        animationTime);
                }
            }
            ++commandIndex;
            continue;
        }
        if (command.kind == DrawCommandKind::TerrainTile && command.tile)
        {
            const sf::Texture* texture =
                textures.find(command.tile->tilesetUid);
            if (!texture)
            {
                ++commandIndex;
                continue;
            }

            const sf::IntRect sourceRect = command.tile->animation
                                               ? animationSourceRect(
                                                     command.tile->sourceRect,
                                                     *command.tile->animation,
                                                     animationTime)
                                               : command.tile->sourceRect;
            sf::Sprite sprite(*texture, sourceRect);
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
        ++commandIndex;
    }

    // Draw entity UI children (health bars, tool palettes, etc.) after all
    // entity sprites, using the UI resources stored in the scene.
    if (scene.uiAssets && scene.uiRenderers && scene.uiFont)
    {
        for (const RenderQueue::UiChildDrawItem& item :
             queue.uiChildDraws)
        {
            if (item.child)
            {
                item.child->draw(
                    target,
                    *scene.uiAssets,
                    *scene.uiRenderers,
                    *scene.uiFont,
                    item.context);
            }
        }
    }
}
}

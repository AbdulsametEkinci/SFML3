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
#include <cstdint>

namespace
{
bool sameRect(const sf::IntRect& lhs, const sf::IntRect& rhs)
{
    return lhs.position == rhs.position && lhs.size == rhs.size;
}
}

namespace Rendering
{
void RenderCommandExecutor::prepareTerrainBatches(
    const RenderScene& scene)
{
    m_terrainBatches.clear();
    m_terrainBatchStarts.clear();
    m_terrainBatches.reserve(scene.tiles.size());

    int maximumLevel = 0;
    for (const TerrainTileVisual& tile : scene.tiles)
    {
        maximumLevel = std::max(maximumLevel, tile.level);
    }

    for (int level = 0; level <= maximumLevel; ++level)
    {
        TerrainBatch* currentBatch = nullptr;
        for (const TerrainTileVisual& tile : scene.tiles)
        {
            if (tile.level != level || tile.wall)
            {
                continue;
            }

            if (!currentBatch ||
                currentBatch->tilesetUid != tile.tilesetUid)
            {
                const std::size_t batchIndex =
                    m_terrainBatches.size();
                m_terrainBatches.emplace_back();
                currentBatch = &m_terrainBatches.back();
                currentBatch->tilesetUid = tile.tilesetUid;
                m_terrainBatchStarts.emplace(&tile, batchIndex);
            }

            appendTerrainTile(*currentBatch, tile);
        }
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

bool RenderCommandExecutor::queueMatchesTerrainBatch(
    const RenderQueue& queue,
    std::size_t commandIndex,
    const TerrainBatch& batch)
{
    if (commandIndex + batch.tiles.size() > queue.commands.size())
    {
        return false;
    }

    for (std::size_t index = 0; index < batch.tiles.size(); ++index)
    {
        const DrawCommand& command =
            queue.commands[commandIndex + index];
        if (command.kind != DrawCommandKind::TerrainTile ||
            command.tile != batch.tiles[index] ||
            !command.entityParts.empty() ||
            !command.solidTriangles.empty())
        {
            return false;
        }
    }
    return true;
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

        const auto drawSprite =
            [&](sf::IntRect sourceRect,
                sf::Vector2f position,
                sf::Color color)
        {
            if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0)
            {
                return;
            }
            sf::Sprite sprite(*texture, sourceRect);
            sprite.setPosition(position);
            sprite.setScale(part.scale);
            sprite.setColor(color);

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

        if (!part.verticalReveal)
        {
            drawSprite(part.sourceRect, part.position, part.color);
            return;
        }

        sf::Color ghostColor = part.color;
        ghostColor.a = static_cast<std::uint8_t>(std::lround(
            static_cast<float>(ghostColor.a) * std::clamp(
                part.verticalReveal->ghostOpacity,
                0.0f,
                1.0f)));
        drawSprite(part.sourceRect, part.position, ghostColor);

        const float progress = std::clamp(
            part.verticalReveal->progress,
            0.0f,
            1.0f);
        const int revealTop = static_cast<int>(std::lround(
            static_cast<float>(part.verticalReveal->sourceBottom) -
            static_cast<float>(
                part.verticalReveal->sourceBottom -
                part.verticalReveal->sourceTop) * progress));
        const int partTop = part.sourceRect.position.y;
        const int partBottom = partTop + part.sourceRect.size.y;
        const int opaqueTop = std::max(partTop, revealTop);
        if (opaqueTop >= partBottom)
        {
            return;
        }

        sf::IntRect opaqueRect = part.sourceRect;
        opaqueRect.position.y = opaqueTop;
        opaqueRect.size.y = partBottom - opaqueTop;
        sf::Vector2f opaquePosition = part.position;
        opaquePosition.y +=
            static_cast<float>(opaqueTop - partTop) * part.scale.y;
        drawSprite(opaqueRect, opaquePosition, part.color);
    };

    const auto drawSolidTriangles =
        [&target, &rampMaskBits](
            const std::vector<sf::Vertex>& vertices,
            const RenderRampGeometry* rampMask,
            RampMaskMode maskMode)
    {
        if (vertices.empty())
        {
            return;
        }

        sf::RenderStates states;
        if (rampMask && maskMode != RampMaskMode::None)
        {
            const auto bit = rampMaskBits.find(rampMask);
            if (bit == rampMaskBits.end())
            {
                if (maskMode == RampMaskMode::Inside)
                {
                    return;
                }
            }
            else
            {
                const bool inside = maskMode == RampMaskMode::Inside;
                states.stencilMode = {
                    sf::StencilComparison::Equal,
                    sf::StencilUpdateOperation::Keep,
                    sf::StencilValue{inside ? bit->second : 0u},
                    sf::StencilValue{bit->second},
                    false,
                };
            }
        }

        target.draw(
            vertices.data(),
            vertices.size(),
            sf::PrimitiveType::Triangles,
            states);
    };

    for (std::size_t commandIndex = 0;
         commandIndex < queue.commands.size();)
    {
        const DrawCommand& command = queue.commands[commandIndex];
        if (command.kind == DrawCommandKind::TerrainTile && command.tile)
        {
            const auto batchFound =
                m_terrainBatchStarts.find(command.tile);
            if (batchFound != m_terrainBatchStarts.end())
            {
                TerrainBatch& batch =
                    m_terrainBatches[batchFound->second];
                if (queueMatchesTerrainBatch(
                        queue,
                        commandIndex,
                        batch))
                {
                    drawTerrainBatch(
                        target,
                        batch,
                        textures,
                        animationTime);
                    commandIndex += batch.tiles.size();
                    continue;
                }
            }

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

        // Geometry is emitted first so a projectile sprite at the same depth
        // remains visibly in front of its own trail.
        drawSolidTriangles(
            command.solidTriangles,
            command.rampMask,
            command.rampMaskMode);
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

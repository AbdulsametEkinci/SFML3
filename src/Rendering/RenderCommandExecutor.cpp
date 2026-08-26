#include "RenderCommandExecutor.hpp"

#include "AnimationSampling.hpp"
#include "WorldTextureStore.hpp"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/StencilMode.hpp>
#include <SFML/System/Angle.hpp>

namespace Rendering
{
void RenderCommandExecutor::draw(
    sf::RenderTarget& target,
    const RenderQueue& queue,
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
            // Preserve the original fallback: draw only the outside pass
            // when no stencil bit is available, avoiding a duplicate replay.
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

    for (const DrawCommand& command : queue.commands)
    {
        if (command.kind == DrawCommandKind::TerrainTile && command.tile)
        {
            const sf::Texture* texture =
                textures.find(command.tile->tilesetUid);
            if (!texture)
            {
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
            drawEntityPart(part, command.rampMask, command.rampMaskMode);
        }
    }
}
}

#include "RampStencilPass.hpp"

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/StencilMode.hpp>

namespace
{
constexpr std::size_t maximumRampMasks = 8;
}

namespace Rendering
{
RampMaskBits RampStencilPass::prepare(
    sf::RenderTarget& target,
    const RenderQueue& queue,
    const RenderScene& scene) const
{
    RampMaskBits result;
    for (const DrawCommand& command : queue.commands)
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

        const OnRampTileGroup* overlay =
            scene.findOnRampTiles(ramp->id);
        if (!overlay)
        {
            continue;
        }

        sf::RenderStates cutoutStates;
        cutoutStates.stencilMode = {
            sf::StencilComparison::Always,
            sf::StencilUpdateOperation::Zero,
            sf::StencilValue{0u},
            sf::StencilValue{bit},
            true,
        };
        for (const TerrainTileVisual& tile : overlay->tiles)
        {
            if (tile.sourceRect.size.x <= 0 ||
                tile.sourceRect.size.y <= 0)
            {
                continue;
            }

            sf::RectangleShape cutout(
                {
                    static_cast<float>(tile.sourceRect.size.x),
                    static_cast<float>(tile.sourceRect.size.y),
                });
            cutout.setPosition(tile.position);
            target.draw(cutout, cutoutStates);
        }
    }
    return result;
}
}

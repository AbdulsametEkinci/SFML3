#include "RampStencilPass.hpp"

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
    const RenderQueue& queue) const
{
    RampMaskBits result;
    for (const DrawCommand& command : queue.commands)
    {
        if (!command.rampMask ||
            command.rampMaskMode == RampMaskMode::None ||
            result.find(command.rampMask) != result.end() ||
            result.size() >= maximumRampMasks)
        {
            continue;
        }

        const sf::FloatRect& mask =
            command.rampMask->upperLevelPromotionMask;
        if (mask.size.x <= 0.0f || mask.size.y <= 0.0f)
        {
            continue;
        }

        result.emplace(command.rampMask, 1u << result.size());
    }

    if (result.empty())
    {
        return result;
    }

    target.clearStencil(sf::StencilValue{0u});
    for (const auto& [ramp, bit] : result)
    {
        const sf::FloatRect& mask = ramp->upperLevelPromotionMask;
        sf::RectangleShape rectangle(mask.size);
        rectangle.setPosition(mask.position);

        sf::RenderStates states;
        states.stencilMode = {
            sf::StencilComparison::Always,
            sf::StencilUpdateOperation::Replace,
            sf::StencilValue{bit},
            sf::StencilValue{bit},
            true,
        };
        target.draw(rectangle, states);
    }
    return result;
}
}

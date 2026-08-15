#include "EntityRenderPartBuilder.hpp"

#include <algorithm>
#include <cmath>

namespace
{
void appendPart(
    Rendering::EntityRenderPartSet& result,
    const Rendering::RenderActor& actor,
    Rendering::EntityRenderPartKind kind,
    const sf::IntRect& sourceRect,
    sf::Vector2f drawOffset,
    sf::Vector2f localSortOffset,
    sf::Vector2f spriteTopLeft)
{
    if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0)
    {
        return;
    }

    result.parts.push_back(
        {
            actor,
            kind,
            sourceRect,
            drawOffset,
            spriteTopLeft + drawOffset,
            localSortOffset,
            spriteTopLeft + localSortOffset,
        });
}
}

namespace Rendering
{
EntityRenderPartSet EntityRenderPartBuilder::build(
    const std::vector<RenderActor>& actors) const
{
    EntityRenderPartSet result;
    result.parts.reserve(actors.size() * 2);

    for (const RenderActor& actor : actors)
    {
        if (!actor.entity || !actor.visual)
        {
            result.unresolvedActors.push_back(actor);
            continue;
        }

        const EntityVisual& visual = *actor.visual;
        const sf::IntRect& source = visual.textureRect;
        if (source.size.x <= 0 || source.size.y <= 0 ||
            visual.displaySize.x <= 0.0f || visual.displaySize.y <= 0.0f)
        {
            result.unresolvedActors.push_back(actor);
            continue;
        }

        const sf::Vector2f localPivot{
            std::clamp(
                std::round(visual.pivot.x * visual.displaySize.x),
                0.0f,
                visual.displaySize.x),
            std::clamp(
                std::round(visual.pivot.y * visual.displaySize.y),
                0.0f,
                visual.displaySize.y),
        };
        const sf::Vector2f spriteTopLeft =
            actor.entity->getPosition() - localPivot;
        const float sourceScaleY =
            static_cast<float>(source.size.y) / visual.displaySize.y;
        const int splitPixels = std::clamp(
            static_cast<int>(std::lround(localPivot.y * sourceScaleY)),
            0,
            source.size.y);
        const float displayScaleY =
            visual.displaySize.y / static_cast<float>(source.size.y);

        const sf::IntRect upperSource{
            source.position,
            {source.size.x, splitPixels},
        };
        appendPart(
            result,
            actor,
            EntityRenderPartKind::Upper,
            upperSource,
            {},
            localPivot,
            spriteTopLeft);

        const sf::IntRect lowerSource{
            {source.position.x, source.position.y + splitPixels},
            {source.size.x, source.size.y - splitPixels},
        };
        appendPart(
            result,
            actor,
            EntityRenderPartKind::Lower,
            lowerSource,
            {0.0f, static_cast<float>(splitPixels) * displayScaleY},
            {localPivot.x, visual.displaySize.y},
            spriteTopLeft);
    }

    return result;
}
}

#include "SfmlDrawExecutor.hpp"

#include <SFML/Graphics/Sprite.hpp>

namespace Rendering
{
void SfmlDrawExecutor::execute(
    sf::RenderTarget& target,
    const FrameRenderPlan& plan,
    const TextureStore& textures) const
{
    for (const DrawCommand& command : plan.commands)
    {
        if (command.kind == DrawCommandKind::Tile && command.tile)
        {
            drawTile(target, *command.tile, textures);
        }
        else if (command.kind == DrawCommandKind::Entity &&
                 command.entityPart.actor.entity &&
                 command.entityPart.actor.visual)
        {
            drawEntityPart(target, command.entityPart, textures);
        }
    }
}

void SfmlDrawExecutor::drawTile(
    sf::RenderTarget& target,
    const VisualTile& tile,
    const TextureStore& textures) const
{
    const sf::Texture* texture = textures.find(tile.tilesetUid);
    if (!texture)
    {
        return;
    }

    sf::Sprite sprite(*texture, tile.textureRect);
    sprite.setPosition(tile.position);
    target.draw(sprite);
}

void SfmlDrawExecutor::drawEntityPart(
    sf::RenderTarget& target,
    const EntityRenderPart& part,
    const TextureStore& textures) const
{
    const RenderActor& actor = part.actor;
    if (!actor.entity || !actor.visual)
    {
        return;
    }

    const sf::Texture* texture = textures.find(actor.visual->tilesetUid);
    if (!texture || part.sourceRect.size.x <= 0 ||
        part.sourceRect.size.y <= 0 ||
        actor.visual->textureRect.size.x <= 0 ||
        actor.visual->textureRect.size.y <= 0)
    {
        return;
    }

    sf::Sprite sprite(*texture, part.sourceRect);
    sprite.setScale(
        {
            actor.visual->displaySize.x /
                static_cast<float>(actor.visual->textureRect.size.x),
            actor.visual->displaySize.y /
                static_cast<float>(actor.visual->textureRect.size.y),
        });

    sprite.setPosition(part.drawPosition);
    target.draw(sprite);
}
}

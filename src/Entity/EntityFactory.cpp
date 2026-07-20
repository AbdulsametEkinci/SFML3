#include "EntityFactory.hpp"

#include "HeroAnimationResources.hpp"

#include <iostream>

namespace
{
Animation::Clip heroClip(
    const TextureManager& textures,
    int textureId,
    int frameCount,
    float framesPerSecond,
    bool loop)
{
    return {textures.get(textureId), frameCount, framesPerSecond, loop};
}

void configureHeroAnimations(Hero& hero, const TextureManager& textures)
{
    hero.setAnimations(
        {
            heroClip(textures, HeroAnimationResources::idleTextureId, 8, 8.0f, true),
            heroClip(textures, HeroAnimationResources::runTextureId, 6, 12.0f, true),
            heroClip(textures, HeroAnimationResources::guardTextureId, 6, 8.0f, true),
            heroClip(textures, HeroAnimationResources::attack1TextureId, 4, 12.0f, false),
            heroClip(textures, HeroAnimationResources::attack2TextureId, 4, 12.0f, false),
        });
}
}

std::unique_ptr<Hero> EntityFactory::createHero(const HeroSpawn& spawn, const TextureManager& textures)
{
    std::shared_ptr<const sf::Texture> texture = textures.get(spawn.tilesetUid);
    if (!texture)
    {
        std::cerr << "[EntityFactory] Missing Hero texture tileset=" << spawn.tilesetUid << "\n";
        return nullptr;
    }

    auto hero = std::make_unique<Hero>(spawn, texture);
    configureHeroAnimations(*hero, textures);
    return hero;
}

std::unique_ptr<StaticEntity> EntityFactory::createStaticEntity(
    const EntitySpawn& spawn,
    const TextureManager& textures)
{
    std::shared_ptr<const sf::Texture> texture = textures.get(spawn.tilesetUid);
    if (!texture)
    {
        std::cerr << "[EntityFactory] Missing texture for " << spawn.identifier
                  << " tileset=" << spawn.tilesetUid << "\n";
        return nullptr;
    }

    return std::make_unique<StaticEntity>(spawn, texture);
}

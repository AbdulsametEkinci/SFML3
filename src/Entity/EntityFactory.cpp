#include "EntityFactory.hpp"

#include "EntityAnimationResources.hpp"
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

void configureHeroAnimations(Hero& hero, const HeroSpawn& spawn, const TextureManager& textures)
{
    hero.setAnimations(
        {
            heroClip(textures, spawn.tilesetUid, 8, 8.0f, true),
            heroClip(textures, HeroAnimationResources::runTextureId, 6, 12.0f, true),
            heroClip(textures, HeroAnimationResources::guardTextureId, 6, 8.0f, true),
            heroClip(textures, HeroAnimationResources::attack1TextureId, 4, 12.0f, false),
            heroClip(textures, HeroAnimationResources::attack2TextureId, 4, 12.0f, false),
        });
}

SceneEntity::AnimationSet movementAnimations(
    const Animation::Clip& idle,
    const Animation::Clip& move)
{
    return {idle, move};
}

void configureSceneEntity(SceneEntity& entity, const EntitySpawn& spawn, const TextureManager& textures)
{
    if (spawn.identifier == "Sheep")
    {
        entity.setSpeed(70.0f);
        entity.setAnimations(
            movementAnimations(
                heroClip(textures, spawn.tilesetUid, 6, 6.0f, true),
                heroClip(textures, EntityAnimationResources::Sheep::moveTextureId, 4, 8.0f, true)));
        return;
    }

    if (spawn.identifier == "AI_Unit")
    {
        entity.setSpeed(115.0f);
        entity.setAnimations(
            movementAnimations(
                heroClip(textures, spawn.tilesetUid, 8, 8.0f, true),
                heroClip(textures, HeroAnimationResources::runTextureId, 6, 12.0f, true)));
        return;
    }

    if (spawn.identifier == "Tree")
    {
        entity.setAnimations(
            movementAnimations(
                heroClip(
                    textures,
                    spawn.tilesetUid,
                    EntityAnimationResources::Tree::idleFrameCount,
                    EntityAnimationResources::Tree::idleFramesPerSecond,
                    true),
                {}));
    }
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
    configureHeroAnimations(*hero, spawn, textures);
    return hero;
}

std::unique_ptr<SceneEntity> EntityFactory::createEntity(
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

    auto entity = std::make_unique<SceneEntity>(spawn, texture);
    configureSceneEntity(*entity, spawn, textures);
    return entity;
}

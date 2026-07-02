#include "EntityFactory.hpp"

#include <iostream>

std::unique_ptr<Hero> EntityFactory::createHero(const HeroSpawn& spawn, const TextureManager& textures)
{
    const sf::Texture* texture = textures.get(spawn.tilesetUid);
    if (!texture)
    {
        std::cerr << "[EntityFactory] Missing Hero texture tileset=" << spawn.tilesetUid << "\n";
        return nullptr;
    }

    return std::make_unique<Hero>(spawn, texture);
}

std::unique_ptr<StaticEntity> EntityFactory::createStaticEntity(
    const EntitySpawn& spawn,
    const TextureManager& textures)
{
    const sf::Texture* texture = textures.get(spawn.tilesetUid);
    if (!texture)
    {
        std::cerr << "[EntityFactory] Missing texture for " << spawn.identifier
                  << " tileset=" << spawn.tilesetUid << "\n";
        return nullptr;
    }

    return std::make_unique<StaticEntity>(spawn, texture);
}

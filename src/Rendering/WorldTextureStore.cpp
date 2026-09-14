#include "WorldTextureStore.hpp"

#include <filesystem>
#include <iostream>
#include <set>

namespace
{
void collectEntityTilesets(
    const Rendering::EntityVisual& entity,
    std::set<int>& result)
{
    result.insert(entity.animation.idle.tilesetUid);
    if (entity.animation.moving)
    {
        result.insert(entity.animation.moving->tilesetUid);
    }
    if (entity.animation.attacking)
    {
        result.insert(entity.animation.attacking->tilesetUid);
    }
    if (entity.animation.attackingSecondary)
    {
        result.insert(entity.animation.attackingSecondary->tilesetUid);
    }
    if (entity.animation.defending)
    {
        result.insert(entity.animation.defending->tilesetUid);
    }
    for (const Rendering::DirectionalAnimationClipVisual& directional :
         entity.animation.directionalAttacks)
    {
        result.insert(directional.clip.tilesetUid);
    }
    for (const Rendering::DirectionalAnimationClipVisual& directional :
         entity.animation.directionalDefences)
    {
        result.insert(directional.clip.tilesetUid);
    }
    for (const Rendering::PawnJobAnimationSetVisual& variant :
         entity.animation.pawnJobVariants)
    {
        result.insert(variant.idle.tilesetUid);
        if (variant.moving)
        {
            result.insert(variant.moving->tilesetUid);
        }
        if (variant.interacting)
        {
            result.insert(variant.interacting->tilesetUid);
        }
    }
    for (const Rendering::PawnCargoAnimationVisual& variant :
         entity.animation.pawnCargoVariants)
    {
        result.insert(variant.moving.tilesetUid);
    }
}

std::set<int> collectRequiredTilesets(const Rendering::RenderScene& scene)
{
    std::set<int> result;
    for (const Rendering::TerrainTileVisual& tile : scene.tiles)
    {
        result.insert(tile.tilesetUid);
    }
    for (const Rendering::EntityVisual& prototype :
         scene.entityPrototypes)
    {
        collectEntityTilesets(prototype, result);
    }
    for (const Rendering::EntityVisual& entity : scene.entities)
    {
        collectEntityTilesets(entity, result);
    }
    for (const Rendering::ResourceEntityVisual& resource :
         scene.resourceVisuals)
    {
        collectEntityTilesets(resource.visual, result);
    }
    for (const Rendering::EntityVisual& dust : scene.dustEffects)
    {
        collectEntityTilesets(dust, result);
    }
    if (scene.arrowProjectile)
    {
        result.insert(scene.arrowProjectile->tilesetUid);
    }

    // Animation clips reference their authored (Blue) tilesets. The render
    // planner resolves those UIDs to faction variants later, so preload every
    // variant whose base tileset is already required.
    for (const Rendering::FactionTilesetVariant& variant :
         scene.factionTilesetVariants)
    {
        if (result.find(variant.baseTilesetUid) != result.end())
        {
            result.insert(variant.variantTilesetUid);
        }
    }
    return result;
}
}

namespace Rendering
{
bool WorldTextureStore::loadRequiredTextures(const RenderScene& scene)
{
    m_textures.clear();
    std::set<int> requiredTilesets = collectRequiredTilesets(scene);

    for (const TilesetAsset& tileset : scene.tilesets)
    {
        if (requiredTilesets.find(tileset.uid) == requiredTilesets.end())
        {
            continue;
        }

        auto texture = std::make_unique<sf::Texture>();
        if (!texture->loadFromFile(std::filesystem::path(tileset.path)))
        {
            std::cerr << "[WorldTextureStore] Texture could not be loaded: "
                      << tileset.path << "\n";
            m_textures.clear();
            return false;
        }
        m_textures[tileset.uid] = std::move(texture);
        requiredTilesets.erase(tileset.uid);
    }

    if (!requiredTilesets.empty())
    {
        std::cerr << "[WorldTextureStore] Missing tileset uid="
                  << *requiredTilesets.begin() << "\n";
        m_textures.clear();
        return false;
    }
    return true;
}

const sf::Texture* WorldTextureStore::find(int tilesetUid) const
{
    const auto found = m_textures.find(tilesetUid);
    return found != m_textures.end() ? found->second.get() : nullptr;
}
}

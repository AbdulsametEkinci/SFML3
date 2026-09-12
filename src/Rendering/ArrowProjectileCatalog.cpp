#include "ArrowProjectileCatalog.hpp"

namespace
{
constexpr int arrowProjectileTilesetUid = 110029;
const Rendering::AlternateAnimationAsset arrowAsset{
    arrowProjectileTilesetUid,
    "Arrow",
    Rendering::AsepriteAnimationId::ArcherArrow,
};
}

namespace Rendering
{
const AlternateAnimationAsset& arrowProjectileAsset()
{
    return arrowAsset;
}
}

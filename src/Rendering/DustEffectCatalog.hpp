#pragma once

#include "RenderScene.hpp"

#include <SFML/System/Vector2.hpp>

namespace Rendering
{
// Fixed presentation-only visual for a runtime effect prefab (for now the
// dust puffs on unit defeat). It is not authored in LDtk and not an
// EntityKind: it is drawn at the authored display size below, anchored to
// the defeated entity's body.
struct DustEffectDefinition
{
    int tilesetUid = -1;
    const char* identifier = "";
    const char* texturePath = "";
    sf::Vector2i frameSize;
    // The authored on-screen footprint in world pixels (96 x 96 = 1.5x the
    // 64 x 64 frame). Drawn size is this constant, not the source entity's.
    sf::Vector2f displaySize;
    sf::Vector2f anchorPivot;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};

// The centered puff that starts immediately (10 frames * 100 ms = 1.0 s).
[[nodiscard]] const DustEffectDefinition& dustMainDefinition();

// The offset puff (8 frames * 100 ms) that starts 0.2 s late so it ends at
// the same 1.0 s as the main puff.
[[nodiscard]] const DustEffectDefinition& dustOverlayDefinition();

// Total seconds the dust animation plays before it is removed (1.0 s).
[[nodiscard]] float dustTotalDuration();

// Appends the main (Dust02) then overlay (Dust01) tilesets and visuals once,
// returning the main visual. Both live in scene.dustEffects. stableOrder is
// applied to both dusts so they draw in front of world entities (a value
// larger than every entity's stableOrder).
const EntityVisual* appendDustEffectVisual(
    RenderScene& scene,
    std::size_t stableOrder);
}

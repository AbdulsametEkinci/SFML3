#pragma once

#include "RenderEffectProfile.hpp"
#include "RenderScene.hpp"

namespace Rendering
{
// Fixed presentation-only visual for a runtime effect prefab (for now the
// dust puffs on unit defeat). It is not authored in LDtk and not an
// EntityKind: it is drawn at the authored display size below, anchored to
// the defeated entity's body.
// The centered puff that starts immediately (10 frames * 100 ms = 1.0 s).
// Appends the main (Dust02) then overlay (Dust01) tilesets and visuals once,
// returning the main visual. Both live in scene.dustEffects. stableOrder is
// applied to both dusts so they draw in front of world entities (a value
// larger than every entity's stableOrder).
const EntityVisual* appendDustEffectVisual(
    RenderScene& scene,
    const DustEffectDefinition& main,
    const DustEffectDefinition& overlay,
    std::size_t stableOrder);
}

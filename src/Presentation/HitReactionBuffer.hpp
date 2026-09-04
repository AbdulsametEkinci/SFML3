#pragma once

#include "HitReactionCatalog.hpp"
#include "WorldSnapshot.hpp"

#include "../World/EntityId.hpp"

#include <vector>

namespace Presentation
{
// Shared mechanics for entity hit/action reactions: owns a transient list of
// reactions (entity + style + facing + elapsed) and advances/renders them into
// a render snapshot. It holds no gameplay behavior and no event logic; a
// subscriber (AttackerFeedback, TargetDamageFeedback) decides which event it
// reacts to and which entity (attacker vs target) to direct each reaction to.
class HitReactionBuffer
{
public:
    void clear();
    void addReaction(
        EntityId entity,
        HitReactionStyle style,
        float directionSign);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    struct HitReaction
    {
        EntityId entity;
        HitReactionStyle style = HitReactionStyle::None;
        float directionSign = 1.0f;
        float elapsed = 0.0f;
    };

    std::vector<HitReaction> m_reactions;
};
}

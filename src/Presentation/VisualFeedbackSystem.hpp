#pragma once

#include "WorldSnapshot.hpp"
#include "../Gameplay/GameplayEvent.hpp"

#include <vector>

namespace Presentation
{
class VisualFeedbackSystem
{
public:
    void reset();
    void consume(const Gameplay::GameplayEventBuffer& events);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    enum class HitReactionStyle
    {
        TreeSway,
        SheepBounce,
        GoldImpact,
    };

    struct HitReaction
    {
        EntityId entity;
        HitReactionStyle style = HitReactionStyle::TreeSway;
        float directionSign = 1.0f;
        float elapsed = 0.0f;
    };

    std::vector<HitReaction> m_hitReactions;
};
}

#pragma once

#include "WorldSnapshot.hpp"
#include "HitReactionCatalog.hpp"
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
    struct HitReaction
    {
        EntityId entity;
        HitReactionStyle style = HitReactionStyle::None;
        float directionSign = 1.0f;
        float elapsed = 0.0f;
    };

    std::vector<HitReaction> m_hitReactions;
};
}

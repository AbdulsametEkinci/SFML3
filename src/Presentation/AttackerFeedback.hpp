#pragma once

#include "GameplayEventPublisher.hpp"
#include "HitReactionBuffer.hpp"
#include "WorldSnapshot.hpp"
#include "../Gameplay/GameplayEvent.hpp"

namespace Presentation
{
// Presentation-only reaction to the attacker side of a combat impact. It
// subscribes only to the mid-swing AttackImpactEvent and directs its reaction
// to event.attacker, resolved generically through the event (never a concrete
// entity kind). Any unit that attacks produces the same impact flow.
class AttackerFeedback
{
public:
    void reset();
    void connect(GameplayEventPublisher& publisher);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    void handleImpact(const Gameplay::AttackImpactEvent& event);

    HitReactionBuffer m_buffer;
};
}

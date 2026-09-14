#pragma once

#include "GameplayEventPublisher.hpp"
#include "HitReactionBuffer.hpp"
#include "WorldSnapshot.hpp"
#include "../Gameplay/GameplayEvent.hpp"
#include "../Rendering/RenderScene.hpp"

#include <array>
#include <optional>

namespace Presentation
{
// Presentation-only reaction to the target side of confirmed damage. It
// subscribes only to EntityDamagedEvent and directs its reaction to
// event.target: a combat hit for unit kinds, or the kind-authored reaction
// (tree sway, sheep bounce, gold impact) for harvestable sources.
class TargetDamageFeedback
{
public:
    void reset();
    void setProfiles(
        const std::vector<Rendering::EntityHitReactionProfile>& profiles);
    void connect(GameplayEventPublisher& publisher);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    void handleDamaged(const Gameplay::EntityDamagedEvent& event);

    HitReactionBuffer m_buffer;
    std::array<
        std::optional<HitReactionStyle>,
        static_cast<std::size_t>(EntityKind::Count)> m_styles;
};
}

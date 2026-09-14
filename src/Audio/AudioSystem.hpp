#pragma once

#include "../Gameplay/GameplayEvent.hpp"
#include "AudioPlayer.hpp"
#include "VoiceManager.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>
#include <unordered_set>

namespace Presentation
{
class GameplayEventPublisher;

// General presentation audio service. Cadence sounds (footstep, work strike,
// attack swing) are driven by explicit cues from the animation/gameplay
// owners: the service submits the frame's cues to the VoiceManager, which
// ranks by priority + distance, applies budgets, and (soft) steals the
// lowest-ranked ringing voice for a better newcomer. One-shot damage impacts
// are caught by event straight to the player: combat reactions follow the
// authoritative AttackResolvedEvent, while the work-struck sheep thunk follows
// its authoritative EntityDamagedEvent.
class AudioSystem
{
public:
    void reset();
    [[nodiscard]] bool initialize();

    // Subscribes to the presentation cues and confirmed gameplay facts audio
    // must react to: swing cues play the attack whoosh, work-impact cues the
    // chop/mine strike, footstep cues the walk cadence, resolved combat plays
    // exactly one take-damage/death reaction, and the work-struck sheep thunk
    // arrives on its authoritative harvest event (EntityDamagedEvent).
    void connect(GameplayEventPublisher& publisher);
    void playUiClick();

    // Ranks and allocates this frame's cue batch once per frame. The cue
    // handlers (subscribed in connect()) fill the frame-local request buffer
    // during event publication; here the VoiceManager applies priority,
    // distance, budgets, cooldowns, and voice stealing and hands back the
    // stop/play commands, which AudioPlayer executes on its slot-addressed
    // voices.
    void update(sf::Vector2f listenerPosition);

    // Reclaims cooldown rows whose source no longer exists. Call periodically
    // (not every frame) with the live entity id set; without this the cooldown
    // ledger grows for every unit that ever played and, because new games
    // restart entity ids at 1, a fresh source could inherit a dead one's
    // suppress window.
    void pruneCooldowns(
        const std::unordered_set<std::uint32_t>& aliveSources);

private:
    void submitCue(Audio::AudioCueId cue, int variant,
        sf::Vector2f position, std::uint32_t source);
    void handleResolved(const Gameplay::AttackResolvedEvent& event);
    void handleDamaged(const Gameplay::EntityDamagedEvent& event);
    void handleDeposited(const Gameplay::ResourceDepositedEvent& event);
    void playUiCue(Audio::AudioCueId cue);
    void handleSwingCue(const Gameplay::SwingCue& cue);
    void handleBlocked(const Gameplay::AttackBlockedEvent& event);
    void handleWorkImpactCue(const Gameplay::WorkImpactCue& cue);
    void handleFootstepCue(const Gameplay::FootstepCue& cue);

    Audio::AudioPlayer m_player;
    Audio::VoiceManager m_voiceManager;
};
}

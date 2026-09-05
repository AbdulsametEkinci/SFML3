#pragma once

#include "../Entity/PawnComponent.hpp"
#include "../Gameplay/GameplayEvent.hpp"
#include "AudioPlayer.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Presentation
{
class GameplayEventPublisher;

// A fact describing one entity that is walking THIS frame: who (sourceId),
// where (position, for distance attenuation), and the walk-animation clock
// (motionElapsed) the footstep cadence derives from. Sampled per frame by the
// presenter from the run-animation state, so footsteps stay in step with the
// walking animation.
struct FootstepInput
{
    std::uint32_t sourceId = 0;
    sf::Vector2f position;
    float motionElapsed = 0.0f;
};

// An entity that is mid-strike THIS frame: who (sourceId), the worker
// interact-animation timer (workerElapsed) whose wrap to zero signals a new
// strike, and the job that selects the clip set (Lumberjack -> Chop,
// Miner -> Mine). Sampled per frame by the presenter from the worker animation
// state, so each strike sound fires at the frame the chop animation begins.
struct WorkStrikeInput
{
    std::uint32_t sourceId = 0;
    float workerElapsed = 0.0f;
    PawnJob job = PawnJob::Unassigned;
};

// An entity whose attack swing is playing THIS frame: who (sourceId), the
// kind that selects the weapon clip set, and the animation variant so audio
// pairs the same clip onto the same swing. Sampled per frame by the presenter
// from the action-animation state; the sound fires at the frame the swing
// animation begins, exactly like footstep and strike cadence.
struct SwingInput
{
    std::uint32_t sourceId = 0;
    EntityKind kind = EntityKind::Unknown;
    int variant = 0;
};

// General presentation audio service. Composes footstep, worker strike, and
// attack-swing cadence from the per-entity animation clocks (foot-strike
// sampling) with distance-based attenuation toward the listener. Cadence audio
// needs no gameplay event: confirmation facts already reach the snapshot the
// renderer uses, so the service reacts to the very animation it accompanies.
// One-shot damage impacts are caught by event instead - the hit moment is a
// discrete fact that does not persist in the snapshot.
class AudioSystem
{
public:
    void reset();
    [[nodiscard]] bool initialize();

    // Subscribes to the confirmed gameplay facts audio must react to at the
    // exact moment they happen: a hit (EntityDamagedEvent) plays the
    // take-damage impact clip. Transient one-shot facts are caught here
    // because the animation clocks (footstep/strike/swing) are sampled by
    // update() instead; this subscriber keeps the harm thunk in sync with the
    // hit-shake that reacts to the same event.
    void connect(GameplayEventPublisher& publisher);

    // Composes footstep, strike, and swing cadence once per frame. A walker
    // plays a step each time its walk-animation clock crosses a new stride
    // (0.3s), quieting with distance from the listener; a worker plays its
    // strike set the moment its interact-animation timer starts a new cycle;
    // an attacker plays its swing the frame the swing animation begins.
    void update(
        const std::vector<FootstepInput>& footfalls,
        const std::vector<WorkStrikeInput>& strikes,
        const std::vector<SwingInput>& swings,
        sf::Vector2f listenerPosition);

private:
    void handleDamaged(const Gameplay::EntityDamagedEvent& event);

    Audio::AudioPlayer m_player;
    // Last counted foot-strike stride per walking source. Keeping the previous
    // stride turns the continuous walk clock into edge-triggered footfalls.
    std::unordered_map<std::uint32_t, std::size_t> m_footstepStrideBySource;
    // Last sampled interact-animation timer per striking worker. A worker
    // plays a strike when it first appears or when the timer wraps to a new
    // cycle (the chop animation just started).
    std::unordered_map<std::uint32_t, float> m_strikeElapsedBySource;
    // Whether each attacking source was already mid-swing last frame. Turning
    // the persistent Attacking state into an edge-triggered swing sound: the
    // first frame of the swing fires once, not every frame it is attacking.
    std::unordered_map<std::uint32_t, bool> m_swingPlayingBySource;
};
}
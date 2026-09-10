#pragma once

#include "AudioCue.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>

namespace Audio
{
// One candidate sound for this frame, named by cue. A request is a hint, never
// a promise: the VoiceManager decides whether it actually plays by combining
// the cue's family policy (priority, distance, budgets, cooldowns) with the
// frame's other requests. The request is frame-local and is discarded at the
// end of the frame it was submitted in.
struct AudioRequest
{
    // Which sound family + clip layout the caller wants. The category and
    // budget are derived from this via cueDefinition(); there is no separate
    // category field to go out of sync with the catalog.
    AudioCueId cue = AudioCueId::Count;
    // Extra selector for IndexedVariation cues (e.g. the swing variant).
    // Ignored by Cyclic cues, whose clips advance on every play.
    int clipVariant = 0;
    // World position for distance attenuation toward the listener.
    sf::Vector2f position;
    // Source entity whose action produced this cue. Cooldowns and preferred
    // voices are keyed on (sourceId, category).
    std::uint32_t sourceId = 0;
    // Pre-applied channel attenuation (e.g. speed-based footstep fade, 0..1).
    float volumeGain = 1.0f;
    // Duration of the clip this request will play (filled by AudioSystem from
    // AudioPlayer's buffers). The VoiceManager uses it to track when a voice
    // finishes so a "ringing" slot can be judged idle or steal-able.
    float clipSeconds = 0.0f;
};
}
#pragma once

#include <SFML/System/Vector2.hpp>

#include <cstdint>

namespace Audio
{
// Families of presentation audio. Each family owns a dedicated voice pool in
// AudioPlayer; the VoiceManager uses the category to pick its tuning block:
// priority, attenuation range, voice budget, and per-source spam interval.
enum class AudioCategory
{
    Footstep,
    WorkImpact,
    Swing,
    Impact,
    Death,
    UI,
};

// One candidate sound for this frame. A request is a hint, never a promise:
// the VoiceManager decides whether it actually plays by combining priority,
// distance, budgets, and cooldowns. The request is frame-local and is
// discarded at the end of the frame it was submitted in.
struct AudioRequest
{
    // Resolved at the cue site (e.g. "Sword Attack 2" or "chop 1"); the
    // request only forwards it because AudioPlayer is buffer-pure.
    int clipIndex = 0;
    // World position for distance attenuation toward the listener.
    sf::Vector2f position;
    // Source entity whose action produced this cue. Cooldowns and preferred
    // voices are keyed on (sourceId, category).
    std::uint32_t sourceId = 0;
    AudioCategory category = AudioCategory::UI;
    // 0 means "use the category default" from the VoiceManager tuning block.
    float basePriority = 0.0f;
    // Pre-applied channel attenuation (e.g. footstep speed jitter, 0..1).
    float volumeGain = 1.0f;
    // Duration of the clip this request will play (filled by AudioSystem from
    // AudioPlayer's buffers). The VoiceManager uses it to track when a voice
    // finishes so a "ringing" slot can be judged idle or steal-able.
    float clipSeconds = 0.0f;
};
}
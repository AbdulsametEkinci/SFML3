#pragma once

#include <cstddef>

namespace Audio
{
// Families of presentation audio. Each family owns a dedicated voice pool and
// an allocation policy; AudioPlayer maps a family to its physical voices while
// the VoiceManager uses the family to look up its tuning block.
//
// Order matters: the VoiceManager sizes its slot grid and the pool holders on
// the integer value of the family, so Count must stay the enumerator that
// immediately follows the last real family.
enum class AudioCategory
{
    Footstep,
    WorkImpact,
    Construction,
    Swing,
    Impact,
    Death,
    Deposit,
    Ui,
    Count,
};

// Allocation-side tuning for one family. This is the allocator's policy
// (VoiceManager owns no clips, only slots), while which clips a cue actually
// plays is a CueDefinition concern. Keeping the two apart means adding a sound
// touches at most one policy block and one cue definition - never a switch.
struct CategoryPolicy
{
    // Score multiplier before distance; higher-priority families outrank
    // lower ones at equal proximity.
    float basePriority = 0.0f;
    // Horizontal distance (px) past which the family is inaudible.
    float maxDistance = 0.0f;
    // How many physical voices this family may use at once. AudioPlayer sizes
    // its per-family pool from this exact value, so there is exactly one
    // budget source.
    std::size_t voiceBudget = 0;
    // Minimum seconds between two plays of the same (sourceId, category).
    float minInterval = 0.0f;
    // Base 0..100 playback volume for the family. AudioPlayer scales each play
    // by this * masterVolume * gain.
    float baseVolume = 0.0f;
};

// Tuning block for a family. Play-testing drives these numbers; they are the
// only place a family's allocation characteristics live.
[[nodiscard]] constexpr CategoryPolicy categoryPolicy(
    AudioCategory category)
{
    switch (category)
    {
    case AudioCategory::Footstep:
        return {60.0f, 500.0f, 5u, 0.12f, 55.0f};
    case AudioCategory::WorkImpact:
        return {100.0f, 600.0f, 5u, 0.30f, 60.0f};
    case AudioCategory::Construction:
        // Cadence comes from the hammer clock; tolerate frame timing jitter.
        return {100.0f, 600.0f, 5u, 0.15f, 60.0f};
    case AudioCategory::Swing:
        return {120.0f, 800.0f, 6u, 0.15f, 70.0f};
    case AudioCategory::Impact:
        return {110.0f, 800.0f, 4u, 0.20f, 60.0f};
    case AudioCategory::Death:
        // A lethal reaction must not be suppressed by the victim's recent
        // take-damage cooldown, so death owns a separate high-priority pool.
        return {140.0f, 900.0f, 4u, 0.0f, 70.0f};
    case AudioCategory::Deposit:
        return {130.0f, 800.0f, 4u, 0.05f, 75.0f};
    case AudioCategory::Ui:
        return {200.0f, 0.0f, 2u, 0.05f, 75.0f};
    case AudioCategory::Count:
    default:
        return {};
    }
}
}

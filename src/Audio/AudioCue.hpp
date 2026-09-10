#pragma once

#include "AudioConfig.hpp"

#include <cstddef>

namespace Audio
{
// Stable identity of a playable sound. Cues are what gameplay/producers should
// name when they want something heard; the details (which family it belongs
// to, which clips back it, how clips are chosen) live in CueDefinition, keyed
// by this id. Adding a sound means adding an id here plus a CueDefinition in
// cueDefinition() - the AudioPlayer and VoiceManager never grow switches.
enum class AudioCueId
{
    // Attack whoosh: three clips indexed by the animator's variant slot.
    Swing,
    // Wood chopping strike: cycles chop 1 / chop 3.
    WoodChop,
    // Ore/stone mining strike: cycles mine 1 / mine 4.
    MineStrike,
    // Walk/running loop family: cycles across the grass-run clips.
    Footstep,
    // Hit damage thunk: cycles the two impact hits.
    Impact,
    Count,
};

// Clip selection semantics for a cue's clip set.
enum class ClipVariation
{
    // clipVariant is an index into cueDefinition().clipPaths directly (used
    // by the swing set, where each attack variant is a distinct clip).
    Indexed,
    // clipVariant is ignored; the player cycles forward through the clip set
    // on every play (used by loop-y clip families).
    Cyclic,
};

// Asset-side definition of one cue: which family it feeds and which clips back
// it. This is intentionally separate from CategoryPolicy - the allocator only
// cares about families, the player only about clips.
struct CueDefinition
{
    AudioCategory category = AudioCategory::Count;
    // Which clip slot the attempts use. Clips are referenced by SlotIndex not
    // by path, so missing files keep indices stable (a failed clip never
    // shifts its siblings).
    ClipVariation variation = ClipVariation::Cyclic;
    // How many distinct clip slots this cue owns (the content lives in
    // cueCatalog(), the actual buffers in AudioPlayer).
    std::size_t clipCount = 0;
    // Whether each play should randomize pitch slightly (footsteps), so
    // consecutive plays do not sound loop-like.
    bool pitchJitter = false;
};

// Resolves a cue id to its family + clip layout without naming gameplay types
// (EntityKind/PawnJob never appear here - that mapping stays in AudioLibrary,
// a presentation-side mapper).
[[nodiscard]] constexpr CueDefinition cueDefinition(AudioCueId cue)
{
    switch (cue)
    {
    case AudioCueId::Swing:
        return {AudioCategory::Swing, ClipVariation::Indexed, 3u, false};
    case AudioCueId::WoodChop:
        return {AudioCategory::WorkImpact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::MineStrike:
        return {AudioCategory::WorkImpact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::Footstep:
        return {AudioCategory::Footstep, ClipVariation::Cyclic, 6u, true};
    case AudioCueId::Impact:
        return {AudioCategory::Impact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::Count:
    default:
        return {};
    }
}
}
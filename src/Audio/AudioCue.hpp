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
    // Sword attacks are paired with authored animation variants; Bow attacks
    // cycle independently because Archer currently has one Shoot animation.
    SwordSwing,
    BowSwing,
    SwordBlockedWarrior,
    SwordBlockedLancer,
    // Wood chopping strike: cycles chop 1 / chop 3.
    WoodChop,
    // Ore/stone mining strike: cycles mine 1 / mine 4.
    MineStrike,
    BuildStrike,
    BuildDone,
    // Walk/running loop family: cycles across the grass-run clips.
    Footstep,
    // Direct/projectile hits keep their authored Sword/Bow clip families.
    SwordTakeDamage,
    BowTakeDamage,
    SwordDeath,
    BowDeath,
    UiClick,
    DialogueOpen,
    DropPop,
    Count,
};

// Clip selection semantics for a cue's clip set.
enum class ClipVariation
{
    // Resolve the supplied variant to a fixed clip slot (attack swing sets).
    Indexed,
    // Resolve the next available slot when a cue is submitted. The resulting
    // request carries that exact index, even if voice admission later rejects it.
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
    // Fraction of the current clip protected from a same-source restart.
    float restartFraction = 0.6f;
};

// Resolves a cue id to its family + clip layout without naming gameplay types
// (EntityKind/PawnJob never appear here - that mapping stays in AudioLibrary,
// a presentation-side mapper).
[[nodiscard]] constexpr CueDefinition cueDefinition(AudioCueId cue)
{
    switch (cue)
    {
    case AudioCueId::SwordSwing:
        return {AudioCategory::Swing, ClipVariation::Indexed, 3u, false};
    case AudioCueId::BowSwing:
        return {AudioCategory::Swing, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::SwordBlockedWarrior:
        return {AudioCategory::Impact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::SwordBlockedLancer:
        return {AudioCategory::Impact, ClipVariation::Cyclic, 1u, false};
    case AudioCueId::WoodChop:
        return {AudioCategory::WorkImpact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::MineStrike:
        return {AudioCategory::WorkImpact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::BuildStrike:
        return {AudioCategory::Construction, ClipVariation::Cyclic, 2u, false, 0.0f};
    case AudioCueId::BuildDone:
        return {AudioCategory::Impact, ClipVariation::Cyclic, 1u, false};
    case AudioCueId::Footstep:
        return {AudioCategory::Footstep, ClipVariation::Cyclic, 6u, true};
    case AudioCueId::SwordTakeDamage:
    case AudioCueId::BowTakeDamage:
        return {AudioCategory::Impact, ClipVariation::Cyclic, 2u, false};
    case AudioCueId::SwordDeath:
    case AudioCueId::BowDeath:
        return {AudioCategory::Death, ClipVariation::Cyclic, 1u, false, 0.0f};
    case AudioCueId::UiClick:
        return {AudioCategory::Ui, ClipVariation::Cyclic, 1u, false};
    case AudioCueId::DialogueOpen:
        return {AudioCategory::Ui, ClipVariation::Cyclic, 1u, false};
    case AudioCueId::DropPop:
        return {AudioCategory::Deposit, ClipVariation::Cyclic, 1u, false};
    case AudioCueId::Count:
    default:
        return {};
    }
}
}

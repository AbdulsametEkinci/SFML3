#pragma once

#include "AudioCue.hpp"
#include "AudioRequest.hpp"

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <array>
#include <cstddef>
#include <vector>
#include <optional>

namespace Audio
{
// Loads the clips backing each cue once and plays them on fixed per-family
// pools of voices. The VoiceManager is the allocation authority: it picks a
// (category, slotIndex) for every winning request and this player simply
// executes the stop/play commands on that exact voice. Ownership is soft, so a
// slot can be stolen from a low-ranked sound and handed to a better newcomer.
//
// Data is cue-driven: each AudioCueId owns a fixed list of clip slots (missing
// files leave their slot empty, never shifting siblings), and a family's pool
// is sized from its CategoryPolicy.voiceBudget, so there is a single budget
// source. No gameplay type (EntityKind/PawnJob) is named here - AudioLibrary
// maps those to AudioCueId.
class AudioPlayer
{
public:
    // Loads every clip group independently: a missing or invalid clip never
    // disables the rest. Returns false only when nothing at all could be
    // loaded.
    bool initialize();
    void reset();

    void setVolume(float volume);

    // Resolve once at submission. Index and duration stay paired through admission/play.
    struct ResolvedClip { int index; float seconds; };
    [[nodiscard]] std::optional<ResolvedClip> resolveClip(AudioCueId cue, int variant);

    // Plays the already-resolved clip index on the allocated voice.
    void playSlot(
        AudioCueId cue,
        std::size_t slotIndex,
        int clipVariant,
        float volumeGain = 1.0f);

    // Cuts off the sound currently playing on the slot (stolen by the manager).
    void stopSlot(AudioCategory category, std::size_t slotIndex);

    // Exact duration of a resolved index.
    float clipDuration(AudioCueId cue, int clipVariant) const;

private:
    // Binds the seekable clips a play attempt may read. Index (cue, slot) is
    // fixed; an empty slot means the clip failed to load.
    std::array<std::vector<sf::SoundBuffer>, static_cast<std::size_t>(AudioCueId::Count)> m_clips;
    // Per-family voice pools, sized from categoryPolicy(category).voiceBudget.
    std::array<std::vector<sf::Sound>, static_cast<std::size_t>(AudioCategory::Count)> m_voicePools;
    // Next clip slot for Cyclic cues.
    std::array<std::size_t, static_cast<std::size_t>(AudioCueId::Count)> m_nextClipSlot{};
    // Global 0..1 volume scalar applied on top of each family's base volume
    // (set via setVolume, shared across every family).
    float m_masterVolume = 1.0f;
};
}

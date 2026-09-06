#pragma once

#include "AudioRequest.hpp"

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Audio
{
// Loads the short per-kind swing clips, footstep, chop/mine, and take-damage
// clips once and plays them on fixed pools of voices. The VoiceManager is the
// allocation authority: it picks a (category, slotIndex) for every winning
// request and this player simply executes the stop/play commands on that exact
// voice. Ownership is soft, so a slot can be stolen from a low-ranked sound
// and handed to a better newcomer. Only the take-damage thunk keeps its own
// dedicated per-source pool because it plays straight to the player outside
// the budget (authoritative hit moments must never be starved by a horde).
class AudioPlayer
{
public:
    // Loads every clip group independently: a missing or invalid group (e.g.
    // one sword swing) never disables the others (e.g. footsteps). Returns
    // false only when nothing at all could be loaded.
    bool initialize();
    void reset();

    void setVolume(float volume);

    // Starts the request on the voice addressed by (category, slotIndex).
    // clipIndex is resolved per family: Swing selects into the Attack/ set
    // (0 = "Sword Attack 1", 1 = "Sword Attack 2", 2 = "Sword Attack 3");
    // WorkImpact uses 1 = chop set, 2 = mine set; Footstep cycles internally.
    // volumeGain is a 0..1 attenuation (request channel gain * distance gain)
    // on top of the family's base volume.
    void playSlot(
        AudioCategory category,
        std::size_t slotIndex,
        int clipIndex,
        std::uint32_t sourceId,
        float volumeGain = 1.0f);

    // Cuts off the sound currently playing on the slot (stolen by the manager).
    void stopSlot(AudioCategory category, std::size_t slotIndex);

    // Length in seconds of the clip a request with this (category, clipIndex)
    // would play, so the VoiceManager can track each slot's ring window.
    float clipDuration(AudioCategory category, int clipIndex) const;

    // Plays one hit-impact clip (TakeDamage/ folder) for the entity that just
    // took damage. Triggered by the confirmed impact/damage event, so the
    // thunk lands exactly on the frame the hit applies. Clips cycle across
    // the set. This path is outside the VoiceManager budget.
    void playTakeDamage(std::uint32_t sourceId);

private:
    // The victim's existing dedicated slot, else the first stopped voice,
    // else round-robin. Registers the slot for the source.
    std::size_t assignVoice(
        std::uint32_t sourceId,
        std::vector<sf::Sound>& voices,
        std::unordered_map<std::uint32_t, std::size_t>& voiceBySource,
        std::size_t& nextVoice);

    std::vector<sf::SoundBuffer> m_swingClips;
    std::vector<sf::Sound> m_voices;
    std::size_t m_nextVoice = 0;
    float m_volume = 70.0f;

    std::vector<sf::SoundBuffer> m_footsteps;
    std::vector<sf::Sound> m_footstepVoices;
    std::size_t m_nextFootstepVoice = 0;
    std::size_t m_footstepClipIndex = 0;
    float m_footstepVolume = 55.0f;

    std::vector<sf::SoundBuffer> m_chopClips;
    std::size_t m_chopClipIndex = 0;
    std::vector<sf::SoundBuffer> m_mineClips;
    std::size_t m_mineClipIndex = 0;
    std::vector<sf::Sound> m_workVoices;
    std::size_t m_nextWorkVoice = 0;
    float m_workVolume = 60.0f;

    std::vector<sf::SoundBuffer> m_takeDamageClips;
    std::size_t m_takeDamageClipIndex = 0;
    // Impact hits keep a dedicated per-source pool so a volley of damage
    // events never steals a swing/chop voice from its owner.
    std::vector<sf::Sound> m_impactVoices;
    std::unordered_map<std::uint32_t, std::size_t> m_impactVoiceBySource;
    std::size_t m_nextImpactVoice = 0;
    float m_impactVolume = 60.0f;
};
}
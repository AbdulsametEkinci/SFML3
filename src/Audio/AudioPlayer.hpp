#pragma once

#include "AudioRequest.hpp"
#include "VoiceManager.hpp"

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Audio
{
// Loads the short per-kind swing clips, footstep, chop/mine, and take-damage
// clips once and plays them on fixed pools of voices. The VoiceManager is the
// allocation authority: it picks a (category, slotIndex) for every winning
// request and this player simply executes the stop/play commands on that exact
// voice. Ownership is soft, so a slot can be stolen from a low-ranked sound
// and handed to a better newcomer. Hit impacts are budgeted like every other
// family: a damage volley becomes an Impact request set, and only the
// highest-scored hits get a voice.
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
    // WorkImpact uses 1 = chop set, 2 = mine set; Footstep and Impact cycle
    // internally across their clip sets. volumeGain is a 0..1 attenuation
    // (request channel gain * distance gain) on top of the family's base
    // volume.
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

private:
    std::vector<sf::SoundBuffer> m_swingClips;
    std::vector<sf::Sound> m_voices;
    std::size_t m_nextVoice = 0;

    std::vector<sf::SoundBuffer> m_footsteps;
    std::vector<sf::Sound> m_footstepVoices;
    std::size_t m_nextFootstepVoice = 0;
    std::size_t m_footstepClipIndex = 0;

    std::vector<sf::SoundBuffer> m_chopClips;
    std::size_t m_chopClipIndex = 0;
    std::vector<sf::SoundBuffer> m_mineClips;
    std::size_t m_mineClipIndex = 0;
    std::vector<sf::Sound> m_workVoices;
    std::size_t m_nextWorkVoice = 0;

    std::vector<sf::SoundBuffer> m_takeDamageClips;
    std::size_t m_takeDamageClipIndex = 0;
    // Hit impacts get a fixed pool sized to the Impact family budget; the
    // VoiceManager addresses slots directly, so a damage volley never steals
    // a swing/chop voice from its owner.
    std::vector<sf::Sound> m_impactVoices;
    // Global 0..1 volume scalar applied on top of each family's base volume
    // (set via setVolume, shared across every family).
    float m_masterVolume = 1.0f;
};
}
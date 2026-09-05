#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Audio
{
// Loads the short per-kind swing clips and the grass-footstep clips once and
// plays them on small pools of voices. Each source keeps a dedicated voice per
// sound family (swing, footstep): replaying it restarts from the beginning, so
// a solo attacker/walker never hears two overlapping copies of the same clip
// (a plain round-robin pool would let the previous ~1.4s tail ring into the
// next swing/step). Multiple units still overlap naturally on their own voices.
class AudioPlayer
{
public:
    // Loads every clip group independently: a missing or invalid group (e.g.
    // one sword swing) never disables the others (e.g. footsteps). Returns
    // false only when nothing at all could be loaded.
    bool initialize();
    void reset();

    void setVolume(float volume);
    // Plays a swing using a resolved clip index into the Attack/ set
    // (0 = "Sword Attack 1", 1 = "Sword Attack 2", 2 = "Sword Attack 3").
    // The audio library picks the index from attacker kind + animation
    // variant; the player only turns index -> buffer.
    void playSwing(int clipIndex, std::uint32_t sourceId);
    // Plays one grass-run footstep for a WALKING source (sourceId). The source
    // owns a dedicated voice (same rule as swings), so a single walker never
    // accumulates overlapping duplicate steps. volumeGain is a 0..1
    // attenuation factor applied on top of the footstep base volume: walkers
    // near the listener are louder than far ones.
    void playFootstep(std::uint32_t sourceId, float volumeGain);
    // Plays one impact clip from the wood-chop set (Chop/ folder) for a worker
    // source. Clips cycle across the set so consecutive strikes vary.
    void playChop(std::uint32_t sourceId);
    // Plays one impact clip from the mine set (Mine/ folder) for a worker
    // source. Clips cycle across the set.
    void playMine(std::uint32_t sourceId);
    // Plays one hit-impact clip (TakeDamage/ folder) for the entity that just
    // took damage. Triggered by the confirmed EntityDamagedEvent, so the thunk
    // lands exactly on the frame the damage applies and stays synced with the
    // hit-shake reaction. Clips cycle across the set.
    void playTakeDamage(std::uint32_t sourceId);

private:
    // The source's existing dedicated slot, else the first stopped voice,
    // else round-robin. Registers the slot for the source.
    std::size_t assignVoice(
        std::uint32_t sourceId,
        std::vector<sf::Sound>& voices,
        std::unordered_map<std::uint32_t, std::size_t>& voiceBySource,
        std::size_t& nextVoice);

    std::vector<sf::SoundBuffer> m_swingClips;
    std::vector<sf::Sound> m_voices;
    std::unordered_map<std::uint32_t, std::size_t> m_voiceBySource;
    std::size_t m_nextVoice = 0;
    float m_volume = 70.0f;

    std::vector<sf::SoundBuffer> m_footsteps;
    std::vector<sf::Sound> m_footstepVoices;
    std::unordered_map<std::uint32_t, std::size_t> m_footstepVoiceBySource;
    std::size_t m_nextFootstepVoice = 0;
    std::size_t m_footstepClipIndex = 0;
    float m_footstepVolume = 55.0f;

    std::vector<sf::SoundBuffer> m_chopClips;
    std::size_t m_chopClipIndex = 0;
    std::vector<sf::SoundBuffer> m_mineClips;
    std::size_t m_mineClipIndex = 0;
    float m_workVolume = 60.0f;
    // Workers farm their own pool so a wood-cutting horde never satisfies
    // (and round-robin steals) an attacker's swing voice.
    std::vector<sf::Sound> m_workVoices;
    std::unordered_map<std::uint32_t, std::size_t> m_workVoiceBySource;
    std::size_t m_nextWorkVoice = 0;

    std::vector<sf::SoundBuffer> m_takeDamageClips;
    std::size_t m_takeDamageClipIndex = 0;
    // Impact hits get their own pool just like workers: a volley of damage
    // events must never steal a swing/chop voice away from its owner.
    std::vector<sf::Sound> m_impactVoices;
    std::unordered_map<std::uint32_t, std::size_t> m_impactVoiceBySource;
    std::size_t m_nextImpactVoice = 0;
    float m_impactVolume = 60.0f;
};
}
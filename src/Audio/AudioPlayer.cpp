#include "AudioPlayer.hpp"

#include "AudioConfig.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <random>

namespace
{
// The game-authored clip file names per cue. Slot position is meaningful and
// fixed: a clip that fails to load leaves its slot empty; the others keep
// their indices (a request for clip 2 never silently becomes clip 1).
struct CueClipTable
{
    Audio::AudioCueId cue;
    const char* const* paths;
    std::size_t count;
};

constexpr const char* swordSwingPaths[] = {
    "Assets/Audio/Attack/Sword Attack 1.wav",
    "Assets/Audio/Attack/Sword Attack 2.wav",
    "Assets/Audio/Attack/Sword Attack 3.wav",
};
constexpr const char* bowSwingPaths[] = {
    "Assets/Audio/Attack/Bow Attack 1.wav",
    "Assets/Audio/Attack/Bow Attack 2.wav",
};
constexpr const char* warriorBlockedPaths[] = {
    "Assets/Audio/Defence/Sword Blocked 1.wav",
    "Assets/Audio/Defence/Sword Blocked 2.wav",
};
constexpr const char* lancerBlockedPaths[] = {
    "Assets/Audio/Defence/Sword Blocked 3.wav",
};
constexpr const char* woodChopPaths[] = {
    "Assets/Audio/Chop/chop 1.wav",
    "Assets/Audio/Chop/chop 3.wav",
};
constexpr const char* mineStrikePaths[] = {
    "Assets/Audio/Mine/mine 1.wav",
    "Assets/Audio/Mine/mine 4.wav",
};
constexpr const char* footstepPaths[] = {
    "Assets/Audio/Move/WASD Sound Grass Run 01.wav",
    "Assets/Audio/Move/WASD Sound Grass Run 02.wav",
    "Assets/Audio/Move/WASD Sound Grass Run 03.wav",
    "Assets/Audio/Move/WASD Sound Grass Run 04.wav",
    "Assets/Audio/Move/WASD Sound Grass Run 05.wav",
    "Assets/Audio/Move/WASD Sound Grass Run 06.wav",
};
constexpr const char* buildStrikePaths[] = {
    "Assets/Audio/Build/Build1.ogg",
    "Assets/Audio/Build/Build2.ogg",
};
constexpr const char* buildDonePaths[] = {
    "Assets/Audio/Build/BuildDone.ogg",
};
constexpr const char* swordTakeDamagePaths[] = {
    "Assets/Audio/TakeDamage/Sword Impact Hit 1.wav",
    "Assets/Audio/TakeDamage/Sword Impact Hit 3.wav",
};
constexpr const char* bowTakeDamagePaths[] = {
    "Assets/Audio/TakeDamage/Bow Impact Hit 1.wav",
    "Assets/Audio/TakeDamage/Bow Impact Hit 3.wav",
};
constexpr const char* swordDeathPaths[] = {
    "Assets/Audio/Death/Sword Impact Hit 2.wav",
};
constexpr const char* bowDeathPaths[] = {
    "Assets/Audio/Death/Bow Impact Hit 2.wav",
};
constexpr const char* uiClickPaths[] = {
    "Assets/Audio/UI/Menu/click1.wav",
};
constexpr const char* dialogueOpenPaths[] = {
    "Assets/Audio/UI/SpeechPaper/scrollPaper_.wav",
};
constexpr const char* dropPopPaths[] = {
    "Assets/Audio/UI/DropResourceCastle/Pop.ogg",
};
// Index -> clip file list for every cue, kept next to CueDefinition so the
// two stay in lockstep (cueDefinition().clipCount == table.size()).
constexpr CueClipTable cueClipTables[] = {
    {Audio::AudioCueId::SwordSwing, swordSwingPaths, 3},
    {Audio::AudioCueId::BowSwing, bowSwingPaths, 2},
    {Audio::AudioCueId::SwordBlockedWarrior, warriorBlockedPaths, 2},
    {Audio::AudioCueId::SwordBlockedLancer, lancerBlockedPaths, 1},
    {Audio::AudioCueId::WoodChop, woodChopPaths, 2},
    {Audio::AudioCueId::MineStrike, mineStrikePaths, 2},
    {Audio::AudioCueId::BuildStrike, buildStrikePaths, 2},
    {Audio::AudioCueId::BuildDone, buildDonePaths, 1},
    {Audio::AudioCueId::Footstep, footstepPaths, 6},
    {Audio::AudioCueId::SwordTakeDamage, swordTakeDamagePaths, 2},
    {Audio::AudioCueId::BowTakeDamage, bowTakeDamagePaths, 2},
    {Audio::AudioCueId::SwordDeath, swordDeathPaths, 1},
    {Audio::AudioCueId::BowDeath, bowDeathPaths, 1},
    {Audio::AudioCueId::UiClick, uiClickPaths, 1},
    {Audio::AudioCueId::DialogueOpen, dialogueOpenPaths, 1},
    {Audio::AudioCueId::DropPop, dropPopPaths, 1},
};

const CueClipTable& cueClipTable(Audio::AudioCueId cue)
{
    for (const CueClipTable& table : cueClipTables)
    {
        if (table.cue == cue)
        {
            return table;
        }
    }
    // A cue without a clip table degrades to an empty set (play attempts are
    // silently dropped) instead of crashing the loader.
    static const CueClipTable empty{
        Audio::AudioCueId::Count, nullptr, 0};
    return empty;
}

// Pitch jitter keeps consecutive footsteps from sounding loop-like: each
// footfall plays slightly higher or lower than its neighbors.
constexpr float footstepPitchMin = 0.95f;
constexpr float footstepPitchMax = 1.05f;

std::mt19937& footstepRng()
{
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
} // namespace

namespace Audio
{
bool AudioPlayer::initialize()
{
    // Re-teardown order matters: voices hold the buffers their pool is seeded
    // from, so a voice must outlive nothing. Destroy the voices before the
    // buffers they reference, or a re-initialize leaves sounds pointing at
    // freed buffers.
    for (std::vector<sf::Sound>& pool : m_voicePools)
    {
        pool.clear();
    }
    for (std::vector<sf::SoundBuffer>& clips : m_clips)
    {
        clips.clear();
    }
    m_nextClipSlot.fill(0);

    // Clips are loaded into their fixed slots, not appended: a failed file
    // leaves its slot empty so the cue's clip indices never reflow.
    for (int cueIndex = 0;
         cueIndex < static_cast<int>(AudioCueId::Count);
         ++cueIndex)
    {
        const AudioCueId cue = static_cast<AudioCueId>(cueIndex);
        const CueClipTable& table = cueClipTable(cue);
        const CueDefinition definition = cueDefinition(cue);
        std::vector<sf::SoundBuffer>& clips = m_clips[static_cast<std::size_t>(cue)];
        clips.reserve(definition.clipCount);
        for (std::size_t slot = 0; slot < table.count; ++slot)
        {
            sf::SoundBuffer buffer;
            if (!buffer.loadFromFile(table.paths[slot]))
            {
                std::cerr << "[AudioPlayer] Failed to load "
                          << table.paths[slot] << "\n";
            }
            clips.push_back(std::move(buffer));
        }
    }

    // Each family's pool is sized from its allocation policy - there is one
    // budget source, and the pool can never silently fall behind the manager's
    // slots. Pool voices need a seed buffer at construction (sf::Sound has no
    // default ctor); the family's first loaded clip works because playSlot
    // re-binds the buffer on every play anyway.
    auto seedClip = [&](AudioCategory target) -> const sf::SoundBuffer*
    {
        for (std::size_t ci = 0;
             ci < static_cast<std::size_t>(AudioCueId::Count);
             ++ci)
        {
            const AudioCueId cue = static_cast<AudioCueId>(ci);
            if (cueDefinition(cue).category != target)
            {
                continue;
            }
            const std::vector<sf::SoundBuffer>& clips = m_clips[ci];
            for (const sf::SoundBuffer& clip : clips)
            {
                if (clip.getSampleCount() != 0)
                {
                    return &clip;
                }
            }
        }
        return nullptr;
    };

    for (std::size_t categoryIndex = 0;
         categoryIndex < static_cast<std::size_t>(AudioCategory::Count);
         ++categoryIndex)
    {
        const AudioCategory category =
            static_cast<AudioCategory>(categoryIndex);
        const CategoryPolicy policy = categoryPolicy(category);
        const sf::SoundBuffer* seed = seedClip(category);
        std::vector<sf::Sound>& pool =
            m_voicePools[categoryIndex];
        pool.reserve(policy.voiceBudget);
        for (std::size_t voice = 0; voice < policy.voiceBudget; ++voice)
        {
            if (seed == nullptr)
            {
                break;
            }
            pool.emplace_back(*seed);
            pool.back().setVolume(
                policy.baseVolume * m_masterVolume);
        }
    }

    std::size_t loaded = 0;
    for (const std::vector<sf::SoundBuffer>& clips : m_clips)
    {
        for (const sf::SoundBuffer& clip : clips)
        {
            if (clip.getSampleCount() == 0)
            {
                continue;
            }
            ++loaded;
        }
    }
    std::cerr << "[AudioPlayer] clips=" << loaded
              << " master=" << m_masterVolume << "\n";
    return loaded > 0;
}

void AudioPlayer::reset()
{
    for (std::vector<sf::Sound>& pool : m_voicePools)
    {
        for (sf::Sound& voice : pool)
        {
            voice.stop();
        }
    }
    m_nextClipSlot.fill(0);
}

void AudioPlayer::setVolume(float volume)
{
    // SFML clamps volume to 0..100 itself; the scalar is applied by playSlot
    // on the next play, so already-ringing voices are not restarted here.
    m_masterVolume = std::clamp(volume, 0.0f, 100.0f) / 100.0f;
}

void AudioPlayer::playSlot(
    AudioCueId cue,
    std::size_t slotIndex,
    int clipVariant,
    float volumeGain)
{
    const std::size_t cueIndex = static_cast<std::size_t>(cue);
    if (cueIndex >= m_clips.size())
    {
        return;
    }
    const CueDefinition definition = cueDefinition(cue);
    const std::size_t categoryIndex =
        static_cast<std::size_t>(definition.category);
    if (categoryIndex >= m_voicePools.size())
    {
        return;
    }
    std::vector<sf::Sound>& pool = m_voicePools[categoryIndex];
    if (slotIndex >= pool.size())
    {
        return;
    }

    const auto& clips = m_clips[cueIndex];
    if (clipVariant < 0 || static_cast<std::size_t>(clipVariant) >= clips.size()) return;
    const std::size_t clipSlot = static_cast<std::size_t>(clipVariant);

    sf::Sound& voice = pool[slotIndex];
    const sf::SoundBuffer& buffer = clips[clipSlot];
    if (buffer.getSampleCount() == 0)
    {
        return;
    }
    if (definition.pitchJitter)
    {
        std::uniform_real_distribution<float> pitch(
            footstepPitchMin, footstepPitchMax);
        voice.setPitch(pitch(footstepRng()));
    }
    voice.setVolume(
        categoryPolicy(definition.category).baseVolume *
        m_masterVolume * std::clamp(volumeGain, 0.0f, 1.0f));
    voice.setBuffer(buffer);
    voice.play();
}

void AudioPlayer::stopSlot(
    AudioCategory category,
    std::size_t slotIndex)
{
    const std::size_t categoryIndex =
        static_cast<std::size_t>(category);
    if (categoryIndex >= m_voicePools.size())
    {
        return;
    }
    std::vector<sf::Sound>& pool = m_voicePools[categoryIndex];
    if (slotIndex < pool.size())
    {
        pool[slotIndex].stop();
    }
}

float AudioPlayer::clipDuration(
    AudioCueId cue,
    int clipVariant) const
{
    const std::size_t cueIndex = static_cast<std::size_t>(cue);
    if (cueIndex >= m_clips.size())
    {
        return 0.0f;
    }
    const std::vector<sf::SoundBuffer>& clips = m_clips[cueIndex];
    if (clips.empty())
    {
        return 0.0f;
    }
    if (clipVariant < 0 || static_cast<std::size_t>(clipVariant) >= clips.size()) return 0.0f;
    return clips[static_cast<std::size_t>(clipVariant)].getDuration().asSeconds();
}

std::optional<AudioPlayer::ResolvedClip> AudioPlayer::resolveClip(AudioCueId cue, int variant)
{
    const std::size_t cueIndex = static_cast<std::size_t>(cue);
    if (cueIndex >= m_clips.size() || m_clips[cueIndex].empty()) return std::nullopt;
    const auto& clips = m_clips[cueIndex];
    std::size_t index = std::min(
        static_cast<std::size_t>(std::max(variant, 0)), clips.size() - 1);
    if (cueDefinition(cue).variation == ClipVariation::Cyclic)
    {
        // Advance per resolved request, including cues later rejected by voice admission.
        for (std::size_t attempt = 0; attempt < clips.size(); ++attempt)
        {
            index = m_nextClipSlot[cueIndex]++ % clips.size();
            if (clips[index].getSampleCount() != 0) break;
        }
    }
    if (clips[index].getSampleCount() == 0) return std::nullopt;
    return ResolvedClip{static_cast<int>(index), clips[index].getDuration().asSeconds()};
}

} // namespace Audio

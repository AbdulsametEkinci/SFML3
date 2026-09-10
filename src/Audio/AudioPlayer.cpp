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

constexpr const char* swingPaths[] = {
    "Assets/Audio/Attack/Sword Attack 1.wav",
    "Assets/Audio/Attack/Sword Attack 2.wav",
    "Assets/Audio/Attack/Sword Attack 3.wav",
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
constexpr const char* impactPaths[] = {
    "Assets/Audio/TakeDamage/Sword Impact Hit 1.wav",
    "Assets/Audio/TakeDamage/Sword Impact Hit 3.wav",
};

// Index -> clip file list for every cue, kept next to CueDefinition so the
// two stay in lockstep (cueDefinition().clipCount == table.size()).
constexpr CueClipTable cueClipTables[] = {
    {Audio::AudioCueId::Swing, swingPaths, 3},
    {Audio::AudioCueId::WoodChop, woodChopPaths, 2},
    {Audio::AudioCueId::MineStrike, mineStrikePaths, 2},
    {Audio::AudioCueId::Footstep, footstepPaths, 6},
    {Audio::AudioCueId::Impact, impactPaths, 2},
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

    const std::vector<sf::SoundBuffer>& clips = m_clips[cueIndex];
    // Resolve the clip slot by the cue's own selection rule. For Indexed cues
    // the variant is clamped into the fixed clip range; for Cyclic cues the
    // cursor advances on every attempt and skips empty (failed) slots.
    std::size_t clipSlot = 0;
    if (definition.variation == ClipVariation::Indexed)
    {
        if (clips.empty())
        {
            return;
        }
        clipSlot = clipVariant >= 0
                       ? static_cast<std::size_t>(clipVariant)
                       : 0u;
        clipSlot = std::min(clipSlot, clips.size() - 1u);
    }
    else
    {
        const std::size_t slotCount = clips.size();
        if (slotCount == 0)
        {
            return;
        }
        for (std::size_t attempts = 0; attempts < slotCount; ++attempts)
        {
            std::size_t& cursor = m_nextClipSlot[cueIndex];
            clipSlot = cursor % slotCount;
            ++cursor;
            if (clips[clipSlot].getSampleCount() != 0)
            {
                break;
            }
        }
    }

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
    const CueDefinition definition = cueDefinition(cue);
    std::size_t clipSlot = 0;
    if (definition.variation == ClipVariation::Indexed)
    {
        clipSlot = clipVariant >= 0
                       ? static_cast<std::size_t>(clipVariant)
                       : 0u;
        clipSlot = std::min(clipSlot, clips.size() - 1u);
    }
    else
    {
        clipSlot = m_nextClipSlot[cueIndex] % clips.size();
    }
    return clips[clipSlot].getDuration().asSeconds();
}
} // namespace Audio
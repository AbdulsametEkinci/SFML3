#include "AudioPlayer.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <random>
#include <utility>

namespace
{
constexpr int voiceCount = 8;
constexpr int footstepVoiceCount = 8;
constexpr int workVoiceCount = 8;
constexpr int impactVoiceCount = 4;
constexpr int swingClipCount = 3;
constexpr int footstepClipCount = 6;
constexpr int chopClipCount = 2;
constexpr int mineClipCount = 2;
constexpr int takeDamageClipCount = 2;
// The two game-authored clip names per resource family: chop uses "chop 1"
// and "chop 3", mine uses "mine 1" and "mine 4" - only those exist.
const std::filesystem::path chopClipPaths[chopClipCount] = {
    "Assets/Audio/Chop/chop 1.wav",
    "Assets/Audio/Chop/chop 3.wav",
};
const std::filesystem::path mineClipPaths[mineClipCount] = {
    "Assets/Audio/Mine/mine 1.wav",
    "Assets/Audio/Mine/mine 4.wav",
};
// Only "Sword Impact Hit 1" and "Sword Impact Hit 3" exist for take-damage
// impacts; the two hit variants cycle so consecutive hits vary.
const std::filesystem::path takeDamageClipPaths[takeDamageClipCount] = {
    "Assets/Audio/TakeDamage/Sword Impact Hit 1.wav",
    "Assets/Audio/TakeDamage/Sword Impact Hit 3.wav",
};
// Pitch jitter keeps consecutive footsteps from sounding loop-like: each
// footfall plays slightly higher or lower than its neighbors.
constexpr float footstepPitchMin = 0.95f;
constexpr float footstepPitchMax = 1.05f;
// The restart guard for the take-damage impact clip: a victim struck by
// several attackers' thunks can be hit again while the shared per-source voice
// still rings, and restarting it truncates the buffer and clicks.
constexpr float takeDamageRestartFraction = 0.6f;

std::mt19937& footstepRng()
{
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
}

namespace Audio
{
bool AudioPlayer::initialize()
{
    m_swingClips.clear();
    m_voices.clear();
    m_footsteps.clear();
    m_footstepVoices.clear();
    m_chopClips.clear();
    m_chopClipIndex = 0;
    m_mineClips.clear();
    m_mineClipIndex = 0;
    m_workVoices.clear();
    m_nextWorkVoice = 0;

    m_takeDamageClips.clear();
    m_takeDamageClipIndex = 0;
    m_impactVoices.clear();
    m_impactVoiceBySource.clear();
    m_nextImpactVoice = 0;

    // Each clip group loads independently: a failing swing clip set must not
    // take footsteps (or any other family) down with it.
    for (int index = 1; index <= swingClipCount; ++index)
    {
        char name[96];
        std::snprintf(
            name,
            sizeof(name),
            "Assets/Audio/Attack/Sword Attack %d.wav",
            index);
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(name))
        {
            std::cerr << "[AudioPlayer] Failed to load " << name << "\n";
            continue;
        }
        m_swingClips.push_back(std::move(buffer));
    }
    if (!m_swingClips.empty())
    {
        m_voices.reserve(voiceCount);
        for (int voice = 0; voice < voiceCount; ++voice)
        {
            m_voices.emplace_back(m_swingClips.front());
            m_voices.back().setVolume(m_volume);
        }
    }
    m_nextVoice = 0;

    for (int index = 1; index <= footstepClipCount; ++index)
    {
        char name[96];
        std::snprintf(
            name,
            sizeof(name),
            "Assets/Audio/Move/WASD Sound Grass Run %02d.wav",
            index);
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(name))
        {
            std::cerr << "[AudioPlayer] Failed to load " << name << "\n";
            continue;
        }
        m_footsteps.push_back(std::move(buffer));
    }
    if (!m_footsteps.empty())
    {
        m_footstepVoices.reserve(footstepVoiceCount);
        for (int voice = 0; voice < footstepVoiceCount; ++voice)
        {
            m_footstepVoices.emplace_back(m_footsteps.front());
            m_footstepVoices.back().setVolume(m_footstepVolume);
        }
    }
    m_nextFootstepVoice = 0;
    m_footstepClipIndex = 0;

    for (const std::filesystem::path& path : chopClipPaths)
    {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(path.string()))
        {
            std::cerr << "[AudioPlayer] Failed to load " << path << "\n";
            continue;
        }
        m_chopClips.push_back(std::move(buffer));
    }
    for (const std::filesystem::path& path : mineClipPaths)
    {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(path.string()))
        {
            std::cerr << "[AudioPlayer] Failed to load " << path << "\n";
            continue;
        }
        m_mineClips.push_back(std::move(buffer));
    }
    if (!m_chopClips.empty() || !m_mineClips.empty())
    {
        m_workVoices.reserve(workVoiceCount);
        const sf::SoundBuffer& seed =
            m_chopClips.empty() ? m_mineClips.front() : m_chopClips.front();
        for (int voice = 0; voice < workVoiceCount; ++voice)
        {
            m_workVoices.emplace_back(seed);
            m_workVoices.back().setVolume(m_workVolume);
        }
    }
    m_nextWorkVoice = 0;

    for (const std::filesystem::path& path : takeDamageClipPaths)
    {
        sf::SoundBuffer buffer;
        if (!buffer.loadFromFile(path.string()))
        {
            std::cerr << "[AudioPlayer] Failed to load " << path << "\n";
            continue;
        }
        m_takeDamageClips.push_back(std::move(buffer));
    }
    if (!m_takeDamageClips.empty())
    {
        m_impactVoices.reserve(impactVoiceCount);
        for (int voice = 0; voice < impactVoiceCount; ++voice)
        {
            m_impactVoices.emplace_back(m_takeDamageClips.front());
            m_impactVoices.back().setVolume(m_impactVolume);
        }
    }
    m_nextImpactVoice = 0;

    std::cerr << "[AudioPlayer] swing=" << m_swingClips.size()
              << " footsteps=" << m_footsteps.size()
              << " chop=" << m_chopClips.size()
              << " mine=" << m_mineClips.size()
              << " takeDamage=" << m_takeDamageClips.size()
              << " volume=" << m_volume
              << " footstepVolume=" << m_footstepVolume << "\n";
    return !m_swingClips.empty() || !m_footsteps.empty() ||
           !m_chopClips.empty() || !m_mineClips.empty() ||
           !m_takeDamageClips.empty();
}

void AudioPlayer::reset()
{
    for (sf::Sound& voice : m_voices)
    {
        voice.stop();
    }
    for (sf::Sound& voice : m_footstepVoices)
    {
        voice.stop();
    }
    for (sf::Sound& voice : m_workVoices)
    {
        voice.stop();
    }
    for (sf::Sound& voice : m_impactVoices)
    {
        voice.stop();
    }
    m_impactVoiceBySource.clear();
    m_nextVoice = 0;
    m_nextFootstepVoice = 0;
    m_footstepClipIndex = 0;
    m_chopClipIndex = 0;
    m_mineClipIndex = 0;
    m_nextWorkVoice = 0;
    m_takeDamageClipIndex = 0;
    m_nextImpactVoice = 0;
}

void AudioPlayer::setVolume(float volume)
{
    m_volume = volume;
    for (sf::Sound& voice : m_voices)
    {
        voice.setVolume(m_volume);
    }
}

void AudioPlayer::playSlot(
    AudioCategory category,
    std::size_t slotIndex,
    int clipIndex,
    std::uint32_t sourceId,
    float volumeGain)
{
    sf::Sound* voice = nullptr;
    const sf::SoundBuffer* buffer = nullptr;
    float baseVolume = m_volume;
    bool pitchJitter = false;

    switch (category)
    {
    case AudioCategory::Swing:
        if (slotIndex < m_voices.size() &&
            clipIndex >= 0 &&
            clipIndex < static_cast<int>(m_swingClips.size()))
        {
            voice = &m_voices[slotIndex];
            buffer = &m_swingClips[static_cast<std::size_t>(clipIndex)];
            baseVolume = m_volume;
        }
        break;
    case AudioCategory::WorkImpact:
        if (slotIndex < m_workVoices.size())
        {
            voice = &m_workVoices[slotIndex];
            baseVolume = m_workVolume;
            if (clipIndex == 2 && !m_mineClips.empty())
            {
                const std::size_t mineIndex =
                    m_mineClipIndex % m_mineClips.size();
                ++m_mineClipIndex;
                buffer = &m_mineClips[mineIndex];
            }
            else if (!m_chopClips.empty())
            {
                const std::size_t chopIndex =
                    m_chopClipIndex % m_chopClips.size();
                ++m_chopClipIndex;
                buffer = &m_chopClips[chopIndex];
            }
        }
        break;
    case AudioCategory::Footstep:
        if (slotIndex < m_footstepVoices.size() &&
            !m_footsteps.empty())
        {
            voice = &m_footstepVoices[slotIndex];
            baseVolume = m_footstepVolume;
            const std::size_t footstepIndex =
                m_footstepClipIndex % m_footsteps.size();
            ++m_footstepClipIndex;
            buffer = &m_footsteps[footstepIndex];
            pitchJitter = true;
        }
        break;
    case AudioCategory::Impact:
    case AudioCategory::Death:
    case AudioCategory::UI:
    default:
        break;
    }

    if (!voice || !buffer || buffer->getSampleCount() == 0)
    {
        return;
    }
    if (pitchJitter)
    {
        std::uniform_real_distribution<float> pitch(
            footstepPitchMin, footstepPitchMax);
        voice->setPitch(pitch(footstepRng()));
    }
    voice->setVolume(
        baseVolume * std::clamp(volumeGain, 0.0f, 1.0f));
    voice->setBuffer(*buffer);
    voice->play();
}

void AudioPlayer::stopSlot(
    AudioCategory category,
    std::size_t slotIndex)
{
    switch (category)
    {
    case AudioCategory::Swing:
        if (slotIndex < m_voices.size())
        {
            m_voices[slotIndex].stop();
        }
        break;
    case AudioCategory::WorkImpact:
        if (slotIndex < m_workVoices.size())
        {
            m_workVoices[slotIndex].stop();
        }
        break;
    case AudioCategory::Footstep:
        if (slotIndex < m_footstepVoices.size())
        {
            m_footstepVoices[slotIndex].stop();
        }
        break;
    case AudioCategory::Impact:
    case AudioCategory::Death:
    case AudioCategory::UI:
    default:
        break;
    }
}

float AudioPlayer::clipDuration(
    AudioCategory category,
    int clipIndex) const
{
    switch (category)
    {
    case AudioCategory::Swing:
        if (clipIndex >= 0 &&
            clipIndex < static_cast<int>(m_swingClips.size()))
        {
            return m_swingClips[static_cast<std::size_t>(clipIndex)]
                .getDuration()
                .asSeconds();
        }
        break;
    case AudioCategory::WorkImpact:
        if (clipIndex == 2 && !m_mineClips.empty())
        {
            return m_mineClips[m_mineClipIndex % m_mineClips.size()]
                .getDuration()
                .asSeconds();
        }
        if (!m_chopClips.empty())
        {
            return m_chopClips[m_chopClipIndex % m_chopClips.size()]
                .getDuration()
                .asSeconds();
        }
        break;
    case AudioCategory::Footstep:
        if (!m_footsteps.empty())
        {
            return m_footsteps[m_footstepClipIndex % m_footsteps.size()]
                .getDuration()
                .asSeconds();
        }
        break;
    case AudioCategory::Impact:
    case AudioCategory::Death:
    case AudioCategory::UI:
    default:
        break;
    }
    return 0.0f;
}

std::size_t AudioPlayer::assignVoice(
    std::uint32_t sourceId,
    std::vector<sf::Sound>& voices,
    std::unordered_map<std::uint32_t, std::size_t>& voiceBySource,
    std::size_t& nextVoice)
{
    const auto owned = voiceBySource.find(sourceId);
    if (owned != voiceBySource.end())
    {
        return owned->second;
    }

    std::size_t slot = nextVoice;
    for (std::size_t voice = 0; voice < voices.size(); ++voice)
    {
        if (voices[voice].getStatus() ==
            sf::SoundSource::Status::Stopped)
        {
            slot = voice;
            break;
        }
    }
    nextVoice = (slot + 1) % voices.size();
    voiceBySource[sourceId] = slot;
    return slot;
}

void AudioPlayer::playTakeDamage(std::uint32_t sourceId)
{
    if (m_takeDamageClips.empty() || m_impactVoices.empty())
    {
        return;
    }
    const std::size_t clipIndex =
        m_takeDamageClipIndex % m_takeDamageClips.size();
    ++m_takeDamageClipIndex;
    if (m_takeDamageClips[clipIndex].getSampleCount() == 0)
    {
        return;
    }
    const std::size_t slot = assignVoice(
        sourceId,
        m_impactVoices,
        m_impactVoiceBySource,
        m_nextImpactVoice);
    sf::Sound& voice = m_impactVoices[slot];
    if (voice.getStatus() == sf::SoundSource::Status::Playing)
    {
        // Several attackers' thunks can hit the victim again while the shared
        // per-source voice still rings: don't restart it mid-ring (truncates
        // the buffer and clicks). Ring it out, then a fresh hit plays clean.
        const float duration =
            m_takeDamageClips[clipIndex].getDuration().asSeconds();
        const float played = voice.getPlayingOffset().asSeconds();
        if (duration > 0.0f &&
            played < duration * takeDamageRestartFraction)
        {
            return;
        }
    }
    voice.setVolume(m_impactVolume);
    voice.setBuffer(m_takeDamageClips[clipIndex]);
    voice.play();
}
}
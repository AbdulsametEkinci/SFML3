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
// A swing clip must have played through this fraction of its length before a
// re-attack on the same source may restart it; earlier re-triggers are
// swallowed so a fast attack combo never truncates a whoosh mid-swell.
constexpr float swingRestartFraction = 0.6f;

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
    m_voiceBySource.clear();
    m_footsteps.clear();
    m_footstepVoices.clear();
    m_footstepVoiceBySource.clear();
    m_chopClips.clear();
    m_chopClipIndex = 0;
    m_mineClips.clear();
    m_mineClipIndex = 0;
    m_workVoices.clear();
    m_workVoiceBySource.clear();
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
    m_voiceBySource.clear();
    m_footstepVoiceBySource.clear();
    m_workVoiceBySource.clear();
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

void AudioPlayer::playSwing(int clipIndex, std::uint32_t sourceId)
{
    if (m_voices.empty() ||
        clipIndex < 0 ||
        clipIndex >= static_cast<int>(m_swingClips.size()))
    {
        return;
    }
    const sf::SoundBuffer& buffer =
        m_swingClips[static_cast<std::size_t>(clipIndex)];
    if (buffer.getSampleCount() == 0)
    {
        return;
    }
    const std::size_t slot =
        assignVoice(sourceId, m_voices, m_voiceBySource, m_nextVoice);
    sf::Sound& voice = m_voices[slot];
    if (voice.getStatus() == sf::SoundSource::Status::Playing)
    {
        // A rapid re-attack must not truncate the previous whoosh mid-air:
        // while the clip is still in its attack swell, let it ring instead of
        // restarting from scratch. Restart once it has played through most of
        // its length so a deliberate follow-up swing sounds fresh.
        const float duration = buffer.getDuration().asSeconds();
        const float played = voice.getPlayingOffset().asSeconds();
        if (duration > 0.0f && played < duration * swingRestartFraction)
        {
            return;
        }
    }
    voice.setBuffer(buffer);
    voice.play();
}

void AudioPlayer::playFootstep(
    std::uint32_t sourceId,
    float volumeGain)
{
    if (m_footsteps.empty() || m_footstepVoices.empty())
    {
        return;
    }
    const std::size_t clipIndex = m_footstepClipIndex % m_footsteps.size();
    ++m_footstepClipIndex;
    if (m_footsteps[clipIndex].getSampleCount() == 0)
    {
        return;
    }

    const std::size_t slot = assignVoice(
        sourceId,
        m_footstepVoices,
        m_footstepVoiceBySource,
        m_nextFootstepVoice);
    sf::Sound& voice = m_footstepVoices[slot];
    std::uniform_real_distribution<float> pitch(
        footstepPitchMin, footstepPitchMax);
    voice.setPitch(pitch(footstepRng()));
    voice.setVolume(
        m_footstepVolume * std::clamp(volumeGain, 0.0f, 1.0f));
    voice.setBuffer(m_footsteps[clipIndex]);
    voice.play();
}

void AudioPlayer::playChop(std::uint32_t sourceId)
{
    if (m_chopClips.empty() || m_workVoices.empty())
    {
        return;
    }
    const std::size_t clipIndex = m_chopClipIndex % m_chopClips.size();
    ++m_chopClipIndex;
    if (m_chopClips[clipIndex].getSampleCount() == 0)
    {
        return;
    }
    const std::size_t slot = assignVoice(
        sourceId,
        m_workVoices,
        m_workVoiceBySource,
        m_nextWorkVoice);
    sf::Sound& voice = m_workVoices[slot];
    voice.setVolume(m_workVolume);
    voice.setBuffer(m_chopClips[clipIndex]);
    voice.play();
}

void AudioPlayer::playMine(std::uint32_t sourceId)
{
    if (m_mineClips.empty() || m_workVoices.empty())
    {
        return;
    }
    const std::size_t clipIndex = m_mineClipIndex % m_mineClips.size();
    ++m_mineClipIndex;
    if (m_mineClips[clipIndex].getSampleCount() == 0)
    {
        return;
    }
    const std::size_t slot = assignVoice(
        sourceId,
        m_workVoices,
        m_workVoiceBySource,
        m_nextWorkVoice);
    sf::Sound& voice = m_workVoices[slot];
    voice.setVolume(m_workVolume);
    voice.setBuffer(m_mineClips[clipIndex]);
    voice.play();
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
    voice.setVolume(m_impactVolume);
    voice.setBuffer(m_takeDamageClips[clipIndex]);
    voice.play();
}
}
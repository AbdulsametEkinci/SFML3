#include "AudioSystem.hpp"

#include "../Presentation/GameplayEventPublisher.hpp"
#include "AudioLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace
{
// Time between foot-strike moments. The run loop is 6 frames x 0.1s; two
// footfalls per loop keep a natural stride while matching the walk-animation
// clock the cadence is sampled from.
constexpr float footfallStrideSeconds = 0.30f;
// Beyond this horizontal distance from the listener a footstep is inaudible.
constexpr float footstepMaxDistancePixels = 900.0f;
}

namespace Presentation
{
void AudioSystem::reset()
{
    m_player.reset();
    m_footstepStrideBySource.clear();
    m_strikeElapsedBySource.clear();
    m_swingPlayingBySource.clear();
}

bool AudioSystem::initialize()
{
    return m_player.initialize();
}

void AudioSystem::connect(GameplayEventPublisher& publisher)
{
    publisher.subscribeDamaged(
        [this](const Gameplay::EntityDamagedEvent& event)
        {
            handleDamaged(event);
        });
}

void AudioSystem::handleDamaged(
    const Gameplay::EntityDamagedEvent& event)
{
    // The harm thunk plays at the victim: the damage moment is caught live,
    // so the sound lands exactly with the hit-shake TargetDamageFeedback
    // triggers for the same event. Only units (Hero, Warrior, Lancer, Sheep,
    // Pawn) thunk: trees, gold, and bushes stay silent because their own
    // work-strike sound already announces the blow. Sheep keep the hit sound
    // because they are living prey, not shoveled material.
    if (!isUnitKind(event.targetKind))
    {
        return;
    }
    m_player.playTakeDamage(event.target.value);
}

void AudioSystem::update(
    const std::vector<FootstepInput>& footfalls,
    const std::vector<WorkStrikeInput>& strikes,
    const std::vector<SwingInput>& swings,
    sf::Vector2f listenerPosition)
{
    std::unordered_set<std::uint32_t> walking;
    walking.reserve(footfalls.size());
    for (const FootstepInput& footfall : footfalls)
    {
        walking.insert(footfall.sourceId);

        const std::size_t stride = static_cast<std::size_t>(
            std::max(0.0f, footfall.motionElapsed) /
            footfallStrideSeconds);
        const auto counted = m_footstepStrideBySource.find(footfall.sourceId);
        const bool firstSighting =
            counted == m_footstepStrideBySource.end();
        const bool strideAdvanced =
            !firstSighting && counted->second < stride;
        if (!firstSighting && !strideAdvanced)
        {
            continue;
        }

        if (firstSighting)
        {
            // Walking just started: fire the first footfall immediately so
            // audio reacts the same frame the run animation begins. The
            // current stride is remembered so the next footfall lands a full
            // stride (0.3s) later.
            m_footstepStrideBySource.emplace(footfall.sourceId, stride);
        }
        else
        {
            counted->second = stride;
        }

        const float distance = std::hypot(
            footfall.position.x - listenerPosition.x,
            footfall.position.y - listenerPosition.y);
        const float gain = std::max(
            0.0f,
            1.0f - distance / footstepMaxDistancePixels);
        if (gain <= 0.0f)
        {
            continue;
        }
        m_player.playFootstep(footfall.sourceId, gain);
    }

    // Walkers that stopped this frame leave the stride table so their next
    // walk restarts from the first footfall timing.
    for (auto it = m_footstepStrideBySource.begin();
         it != m_footstepStrideBySource.end();)
    {
        if (walking.count(it->first) == 0)
        {
            it = m_footstepStrideBySource.erase(it);
        }
        else
        {
            ++it;
        }
    }

    std::unordered_set<std::uint32_t> striking;
    striking.reserve(strikes.size());
    for (const WorkStrikeInput& strike : strikes)
    {
        striking.insert(strike.sourceId);

        const auto sampled = m_strikeElapsedBySource.find(strike.sourceId);
        const bool firstSighting = sampled == m_strikeElapsedBySource.end();
        // A new cycle = the interact animation timer restarted (wrapped back
        // toward zero): the chop animation just began, so strike audio fires
        // now instead of at the resource impact.
        const bool cycleStarted =
            !firstSighting && strike.workerElapsed < sampled->second;
        if (!firstSighting && !cycleStarted)
        {
            sampled->second = strike.workerElapsed;
            continue;
        }
        m_strikeElapsedBySource[strike.sourceId] = strike.workerElapsed;

        switch (Audio::workSoundForJob(strike.job))
        {
        case Audio::WorkSound::Chop:
            m_player.playChop(strike.sourceId);
            break;
        case Audio::WorkSound::Mine:
            m_player.playMine(strike.sourceId);
            break;
        case Audio::WorkSound::None:
        default:
            break;
        }
    }

    // Workers that left the Interacting sub-phase this frame drop their timer
    // so the next interaction restarts on its first frame.
    for (auto it = m_strikeElapsedBySource.begin();
         it != m_strikeElapsedBySource.end();)
    {
        if (striking.count(it->first) == 0)
        {
            it = m_strikeElapsedBySource.erase(it);
        }
        else
        {
            ++it;
        }
    }

    std::unordered_set<std::uint32_t> attacking;
    attacking.reserve(swings.size());
    for (const SwingInput& swing : swings)
    {
        attacking.insert(swing.sourceId);
        const auto known = m_swingPlayingBySource.find(swing.sourceId);
        const bool firstSighting =
            known == m_swingPlayingBySource.end();
        const bool alreadyPlaying = !firstSighting && known->second;
        if (alreadyPlaying)
        {
            continue;
        }
        m_swingPlayingBySource[swing.sourceId] = true;
        m_player.playSwing(
            Audio::swingClipIndex(swing.kind, swing.variant),
            swing.sourceId);
    }

    // Attackers whose swing ended this frame leave the table, so the next
    // swing fires again on its first frame.
    for (auto it = m_swingPlayingBySource.begin();
         it != m_swingPlayingBySource.end();)
    {
        if (attacking.count(it->first) == 0)
        {
            it = m_swingPlayingBySource.erase(it);
        }
        else
        {
            ++it;
        }
    }
}
}
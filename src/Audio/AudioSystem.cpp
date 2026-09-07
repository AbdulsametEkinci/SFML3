#include "AudioSystem.hpp"

#include "../Presentation/GameplayEventPublisher.hpp"
#include "AudioLibrary.hpp"

#include <algorithm>

namespace Presentation
{
void AudioSystem::reset()
{
    m_player.reset();
    m_voiceManager.reset();
}

bool AudioSystem::initialize()
{
    return m_player.initialize();
}

void AudioSystem::connect(GameplayEventPublisher& publisher)
{
    publisher.subscribeImpact(
        [this](const Gameplay::AttackImpactEvent& event)
        {
            handleImpact(event);
        });
    publisher.subscribeDamaged(
        [this](const Gameplay::EntityDamagedEvent& event)
        {
            handleDamaged(event);
        });
    publisher.subscribeSwing(
        [this](const Gameplay::SwingCue& cue)
        {
            handleSwingCue(cue);
        });
    publisher.subscribeWorkImpact(
        [this](const Gameplay::WorkImpactCue& cue)
        {
            handleWorkImpactCue(cue);
        });
    publisher.subscribeFootstep(
        [this](const Gameplay::FootstepCue& cue)
        {
            handleFootstepCue(cue);
        });
}

void AudioSystem::pruneCooldowns(
    const std::unordered_set<std::uint32_t>& aliveSources)
{
    m_voiceManager.pruneCooldowns(aliveSources);
}

void AudioSystem::handleImpact(
    const Gameplay::AttackImpactEvent& event)
{
    // The harm thunk plays at the victim the moment the blow connects
    // mid-swing (the attack profile's authored impactFraction): the sound
    // lands together with the knockback push, not when the swing finishes.
    // Only combat-preylike units (Hero, Warrior, Lancer) thunk here; trees,
    // gold, and bushes stay silent because their own work-strike sound
    // already announces the blow. The thunk enters the Impact family budget
    // like any other sound: a damage volley is ranked by priority x distance
    // and only the winning hits get a voice.
    if (!isUnitKind(event.targetKind))
    {
        return;
    }
    m_voiceManager.submit(
        Audio::AudioRequest{
            0,
            event.hitPosition,
            event.target.value,
            Audio::AudioCategory::Impact,
            0.0f,
            1.0f,
            m_player.clipDuration(
                Audio::AudioCategory::Impact, 0),
        });
}

void AudioSystem::handleDamaged(
    const Gameplay::EntityDamagedEvent& event)
{
    // The butcher's sheep is struck through the work loop (no attack impact
    // event), so its harm thunk still follows the authoritative harvest
    // damage - living prey, not shoveled material. Melee units are covered by
    // handleImpact above and must not double-thunk here.
    if (event.targetKind != EntityKind::Sheep)
    {
        return;
    }
    m_voiceManager.submit(
        Audio::AudioRequest{
            0,
            event.position,
            event.target.value,
            Audio::AudioCategory::Impact,
            0.0f,
            1.0f,
            m_player.clipDuration(
                Audio::AudioCategory::Impact, 0),
        });
}

void AudioSystem::handleSwingCue(const Gameplay::SwingCue& cue)
{
    const int clipIndex = Audio::swingClipIndex(cue.attackerKind, cue.variant);
    m_voiceManager.submit(
        Audio::AudioRequest{
            clipIndex,
            cue.position,
            cue.attacker.value,
            Audio::AudioCategory::Swing,
            0.0f,
            1.0f,
            m_player.clipDuration(Audio::AudioCategory::Swing, clipIndex),
        });
}

void AudioSystem::handleWorkImpactCue(const Gameplay::WorkImpactCue& cue)
{
    // The job decides which clip family (chop vs mine); the request forwards
    // that family as its resolved clip selector (1 = Chop, 2 = Mine).
    switch (Audio::workSoundForJob(cue.job))
    {
    case Audio::WorkSound::Chop:
        m_voiceManager.submit(
            Audio::AudioRequest{
                1,
                cue.position,
                cue.worker.value,
                Audio::AudioCategory::WorkImpact,
                0.0f,
                1.0f,
                m_player.clipDuration(
                    Audio::AudioCategory::WorkImpact, 1),
            });
        break;
    case Audio::WorkSound::Mine:
        m_voiceManager.submit(
            Audio::AudioRequest{
                2,
                cue.position,
                cue.worker.value,
                Audio::AudioCategory::WorkImpact,
                0.0f,
                1.0f,
                m_player.clipDuration(
                    Audio::AudioCategory::WorkImpact, 2),
            });
        break;
    case Audio::WorkSound::None:
    default:
        break;
    }
}

void AudioSystem::handleFootstepCue(const Gameplay::FootstepCue& cue)
{
    m_voiceManager.submit(
        Audio::AudioRequest{
            0,
            cue.position,
            cue.walker.value,
            Audio::AudioCategory::Footstep,
            0.0f,
            1.0f,
            m_player.clipDuration(Audio::AudioCategory::Footstep, 0),
        });
}

void AudioSystem::update(sf::Vector2f listenerPosition)
{
    // Snapshot the allocation decisions by value: VoiceManager owns the slot
    // ledger and reuses m_selection across frames, so executing through a
    // live reference would couple apply() to the manager's internal
    // lifecycle. A copy breaks that tie, so a partially applied frame
    // (exception mid-loop) can never leave stale decisions visible to the
    // next publish.
    const Audio::Selection selection =
        m_voiceManager.resolveSelection(listenerPosition);
    // Stolen voices go quiet before their handoff voice starts.
    for (const Audio::SlotStop& stop : selection.stop)
    {
        m_player.stopSlot(stop.slot.category, stop.slot.index);
    }
    for (const Audio::SlotPlay& play : selection.play)
    {
        const float gain = play.distanceGain <= 0.0f
                               ? 0.0f
                               : std::clamp(
                                     play.request.volumeGain,
                                     0.0f,
                                     1.0f) *
                                     play.distanceGain;
        if (gain <= 0.0f)
        {
            continue;
        }
        m_player.playSlot(
            play.slot.category,
            play.slot.index,
            play.request.clipIndex,
            play.request.sourceId,
            gain);
    }
    // Frame-local batch: any leftover request is discarded. The next frame's
    // cues are submitted during the following publish pass; slot leases carry
    // over so a still-ringing tail can be stolen by a better-ranked newcomer.
    m_voiceManager.beginFrame();
}
}
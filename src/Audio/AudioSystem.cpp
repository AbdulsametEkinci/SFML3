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
            Audio::AudioCueId::Impact,
            0,
            event.hitPosition,
            event.target.value,
            1.0f,
            m_player.clipDuration(Audio::AudioCueId::Impact, 0),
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
            Audio::AudioCueId::Impact,
            0,
            event.position,
            event.target.value,
            1.0f,
            m_player.clipDuration(Audio::AudioCueId::Impact, 0),
        });
}

void AudioSystem::handleSwingCue(const Gameplay::SwingCue& cue)
{
    const int clipVariant =
        Audio::swingClipVariantIndex(cue.attackerKind, cue.variant);
    m_voiceManager.submit(
        Audio::AudioRequest{
            Audio::AudioCueId::Swing,
            clipVariant,
            cue.position,
            cue.attacker.value,
            1.0f,
            m_player.clipDuration(
                Audio::AudioCueId::Swing, clipVariant),
        });
}

void AudioSystem::handleWorkImpactCue(const Gameplay::WorkImpactCue& cue)
{
    // The job decides which clip family (chop vs mine); the cue maps the job
    // onto its own clip set and category, so no magic index is forwarded.
    const Audio::AudioCueId workCue = Audio::workCueForJob(cue.job);
    if (workCue == Audio::AudioCueId::Count)
    {
        return;
    }
    m_voiceManager.submit(
        Audio::AudioRequest{
            workCue,
            0,
            cue.position,
            cue.worker.value,
            1.0f,
            m_player.clipDuration(workCue, 0),
        });
}

void AudioSystem::handleFootstepCue(const Gameplay::FootstepCue& cue)
{
    m_voiceManager.submit(
        Audio::AudioRequest{
            Audio::AudioCueId::Footstep,
            0,
            cue.position,
            cue.walker.value,
            1.0f,
            m_player.clipDuration(Audio::AudioCueId::Footstep, 0),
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
            play.request.cue,
            play.slot.index,
            play.request.clipVariant,
            gain);
    }
    // Frame-local batch: any leftover request is discarded. The next frame's
    // cues are submitted during the following publish pass; slot leases carry
    // over so a still-ringing tail can be stolen by a better-ranked newcomer.
    m_voiceManager.beginFrame();
}
}
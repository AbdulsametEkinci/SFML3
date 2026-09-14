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
    publisher.subscribeBuildingCompleted(
        [this](const Gameplay::BuildingCompletedEvent& event)
        {
            submitCue(Audio::AudioCueId::BuildDone, 0,
                event.position, event.building.value);
        });
    publisher.subscribeResolved(
        [this](const Gameplay::AttackResolvedEvent& event)
        {
            handleResolved(event);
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
    publisher.subscribeBlocked(
        [this](const Gameplay::AttackBlockedEvent& event)
        {
            handleBlocked(event);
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
    publisher.subscribeDeposited(
        [this](const Gameplay::ResourceDepositedEvent& event)
        {
            handleDeposited(event);
        });
    publisher.subscribeDialogueOpened(
        [this](const Gameplay::DialogueOpenedEvent&)
        {
            playUiCue(Audio::AudioCueId::DialogueOpen);
        });
}

void AudioSystem::playUiClick()
{
    playUiCue(Audio::AudioCueId::UiClick);
}

void AudioSystem::playUiCue(Audio::AudioCueId cue)
{
    if (const auto clip = m_player.resolveClip(cue, 0))
    {
        m_player.playSlot(
            cue, 0, clip->index, 1.0f);
    }
}

void AudioSystem::pruneCooldowns(
    const std::unordered_set<std::uint32_t>& aliveSources)
{
    m_voiceManager.pruneCooldowns(aliveSources);
}

void AudioSystem::handleResolved(
    const Gameplay::AttackResolvedEvent& event)
{
    // AttackResolvedEvent is emitted at the authored impact/release result,
    // after damage has actually been applied. A lethal hit submits Death
    // instead of TakeDamage, preventing two reactions for one blow.
    if (!isUnitKind(event.targetKind))
    {
        return;
    }
    const Audio::AudioCueId cue = event.targetKilled
                                      ? Audio::deathCueFor(event.delivery)
                                      : Audio::takeDamageCueFor(event.delivery);
    submitCue(cue, 0, event.hitPosition, event.target.value);
}

void AudioSystem::handleDamaged(
    const Gameplay::EntityDamagedEvent& event)
{
    // The butcher's sheep is struck through the work loop (no attack impact
    // event), so its harm thunk still follows the authoritative harvest
    // damage - living prey, not shoveled material. Combat units are covered by
    // handleResolved above and must not double-thunk here.
    if (event.targetKind != EntityKind::Sheep)
    {
        return;
    }
    submitCue(Audio::AudioCueId::SwordTakeDamage, 0,
        event.position, event.target.value);
}

void AudioSystem::handleDeposited(
    const Gameplay::ResourceDepositedEvent& event)
{
    submitCue(Audio::AudioCueId::DropPop, 0,
        event.position, event.castle.value);
}

void AudioSystem::handleSwingCue(const Gameplay::SwingCue& cue)
{
    const Audio::AudioCueId audioCue =
        Audio::swingCueFor(cue.attackerKind);
    const int clipVariant =
        Audio::swingClipVariantIndex(cue.attackerKind, cue.variant);
    submitCue(audioCue, clipVariant, cue.position, cue.attacker.value);
}

void AudioSystem::handleBlocked(
    const Gameplay::AttackBlockedEvent& event)
{
    submitCue(
        Audio::blockedCueFor(event.defenderKind),
        0,
        event.hitPosition,
        event.defender.value);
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
    submitCue(workCue, 0, cue.position, cue.worker.value);
}

void AudioSystem::handleFootstepCue(const Gameplay::FootstepCue& cue)
{
    submitCue(Audio::AudioCueId::Footstep, 0, cue.position, cue.walker.value);
}

void AudioSystem::submitCue(Audio::AudioCueId cue, int variant,
    sf::Vector2f position, std::uint32_t source)
{
    if (const auto clip = m_player.resolveClip(cue, variant))
        m_voiceManager.submit(Audio::AudioRequest{
            cue, clip->index, position, source, 1.0f, clip->seconds});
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

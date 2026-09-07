#pragma once

#include "AudioRequest.hpp"

#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Audio
{
// Shares one physical voice slot, computed per family by the VoiceManager.
// AudioPlayer maps category + index onto its pool of sf::Sound voices.
struct SlotRef
{
    AudioCategory category = AudioCategory::UI;
    std::size_t index = 0;
};

// A slot whose previous sound is cut short: its old owner is reassigned to a
// better-ranked newcomer. Stop commands always execute before play commands.
struct SlotStop
{
    SlotRef slot;
};

// A slot that starts (or restarts) playing this frame.
struct SlotPlay
{
    SlotRef slot;
    AudioRequest request;
    // Distance attenuation derived for this request; scale the play volume.
    float distanceGain = 1.0f;
};

// The frame's allocation decisions: voices to stop (stolen) and voices to
// start (new or renewed).
struct Selection
{
    std::vector<SlotPlay> play;
    std::vector<SlotStop> stop;
};

// Decides which of this frame's audio requests actually get to play and which
// physical voice each winner uses.
//
// Producers only submit cues; the manager is the only authority on whether a
// sound runs. Its model is one combined score:
//
//   score = basePriority * distanceGain
//   distanceGain = clamp(1 - distance / maxDistance(category), 0, 1)
//
// Ownership is soft, not hard. Each family has a budget of slots; a slot keeps
// its source only as a preference. When a new request cannot reclaim its
// preferred slot and no slot is idle, the manager steals the lowest-score
// sound that is still audible and hands its voice to the newcomer. Requests
// sort score-descending, then distance ascending, then sourceId ascending
// (deterministic tie-break). A per-(sourceId, category) cooldown suppresses
// spam so an import with too-fast animation clips cannot flood the pools.
//
// The manager tracks each slot's ring window from the request's clip duration,
// so it knows when a voice is steal-able without owning any sf::Sound. Voice
// construction/playback stays in AudioPlayer, which only executes the stop and
// play commands. Requests never leak across frames - the buffer is a
// frame-local batch, not a queue.
class VoiceManager
{
public:
    // Tuning values for one family. Budgets and intervals are placeholders to
    // be tuned by play-testing, not final gameplay constants.
    struct CategoryConfig
    {
        float basePriority = 0.0f;
        // Horizontal distance (px) past which the family is inaudible.
        float maxDistance = 0.0f;
        // How many physical voices this family may use at once.
        std::size_t voiceBudget = 0;
        // Minimum seconds between two plays of the same (sourceId, category).
        float minInterval = 0.0f;
        // Base dB-free 0..100 playback volume for the family. AudioPlayer
        // scales each play by this * masterVolume * gain, so tuning one
        // family never means editing two files.
        float baseVolume = 0.0f;
    };

    VoiceManager();

    // Drops the cooldown ledger, frees every slot, and resets the cadence
    // clock.
    void reset();

    // Starts a new frame: the previous request batch and allocation decisions
    // are discarded. Slot leases carry over so a ring tail can be stolen by a
    // better-ranked newcomer.
    void beginFrame();

    // Submits one candidate for THIS frame. Requests are resolved together by
    // resolveSelection() before any of them plays.
    void submit(const AudioRequest& request);

    // Applies distance gain + cooldown, sorts by score/distance/sourceId, and
    // allocates the losers' voices to the winners (preferred reuse, idle slot,
    // or a steal of the lowest-score audible sound). Call once per frame,
    // after all submits and before playing. Returns the decisions to execute.
    const Selection& resolveSelection(sf::Vector2f listenerPosition);

    // Forgets cooldown rows for sources that no longer exist, so the ledger
    // cannot grow without bound across a session.
    void pruneCooldowns(
        const std::unordered_set<std::uint32_t>& aliveSources);

    // Tuning block for a family (see the refactor plan's starting values).
    static CategoryConfig categoryConfig(AudioCategory category);

    // Hard cap across all families: the sum of the per-category slot budgets.
    static std::size_t totalBudget();

private:
    struct CooldownKey
    {
        std::uint32_t sourceId;
        AudioCategory category;

        bool operator==(const CooldownKey& other) const
        {
            return sourceId == other.sourceId &&
                   category == other.category;
        }
    };

    struct CooldownKeyHash
    {
        std::size_t operator()(const CooldownKey& key) const
        {
            return (static_cast<std::size_t>(key.sourceId) << 8) ^
                   static_cast<std::size_t>(key.category);
        }
    };

    struct Candidate
    {
        AudioRequest request;
        float score = 0.0f;
        float distance = 0.0f;
        float distanceGain = 1.0f;
    };

    // One physical slot in a family's budget. sourceId == 0 means the slot is
    // free. A slot is "ringing" between startedAt and startedAt + clipSeconds.
    struct Slot
    {
        std::uint32_t sourceId = 0;
        float clipSeconds = 0.0f;
        float startedAt = 0.0f;
        float score = 0.0f;
        AudioRequest request;
        // True once this frame has already allocated the slot to a candidate.
        bool reallocated = false;

        bool ringing(float now) const
        {
            return sourceId != 0 &&
                   now >= startedAt &&
                   now < startedAt + clipSeconds;
        }
    };

    void allocate(
        const std::vector<std::size_t>& order,
        const std::vector<Candidate>& candidates,
        float now);
    void assignSlot(
        AudioCategory category,
        std::size_t slotIndex,
        const Candidate& candidate,
        float now);
    void recordSelection(
        const std::vector<std::size_t>& played,
        float now);

    std::vector<AudioRequest> m_requests;
    // Decisions of the last resolveSelection() call, executed by AudioSystem.
    Selection m_selection;
    // Per-category slot grid, sized voiceBudget slots each.
    std::array<std::vector<Slot>, 6> m_slots;
    // Last second at which a (sourceId, category) actually played.
    std::unordered_map<CooldownKey, float, CooldownKeyHash> m_cooldown;
    // Real-time clock powering the cooldown ledger and slot ring windows.
    sf::Clock m_clock;
};
}
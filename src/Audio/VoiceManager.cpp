#include "VoiceManager.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace Audio
{
namespace
{
constexpr float swingPriority = 120.0f;
constexpr float impactPriority = 110.0f;
constexpr float workPriority = 100.0f;
constexpr float deathPriority = 90.0f;
constexpr float footstepPriority = 60.0f;
constexpr float uiPriority = 30.0f;

constexpr float swingDistance = 800.0f;
constexpr float impactDistance = 800.0f;
constexpr float workDistance = 600.0f;
constexpr float deathDistance = 800.0f;
constexpr float footstepDistance = 500.0f;
constexpr float uiDistance = 500.0f;

constexpr std::size_t swingBudget = 6;
constexpr std::size_t workBudget = 5;
constexpr std::size_t footstepBudget = 5;
constexpr std::size_t impactBudget = 4;
constexpr std::size_t deathBudget = 2;
constexpr std::size_t uiBudget = 2;

constexpr float swingInterval = 0.15f;
constexpr float workInterval = 0.30f;
constexpr float footstepInterval = 0.12f;
constexpr float impactInterval = 0.20f;
constexpr float deathInterval = 0.15f;
constexpr float uiInterval = 0.05f;

constexpr float swingVolume = 70.0f;
constexpr float impactVolume = 60.0f;
constexpr float workVolume = 60.0f;
constexpr float deathVolume = 60.0f;
constexpr float footstepVolume = 55.0f;
constexpr float uiVolume = 50.0f;

// A re-trigger on the source's own slot is swallowed while the previous clip
// still rings through the first fraction of its length, so a rapid combo never
// truncates a whoosh/swell mid-air and a single source never overlaps itself.
constexpr float restartFraction = 0.6f;

// Requests whose producer did not supply a clip length fall back to a short
// ring so the manager can still reason about occupancy.
constexpr float unknownClipSeconds = 0.25f;
}

VoiceManager::VoiceManager()
{
    for (std::size_t category = 0;
         category < m_slots.size();
         ++category)
    {
        m_slots[category].resize(
            categoryConfig(static_cast<AudioCategory>(category))
                .voiceBudget);
    }
}

void VoiceManager::reset()
{
    m_clock.restart();
    m_cooldown.clear();
    m_requests.clear();
    m_selection = {};
    for (std::vector<Slot>& slots : m_slots)
    {
        for (Slot& slot : slots)
        {
            slot = Slot{};
        }
    }
}

void VoiceManager::beginFrame()
{
    m_requests.clear();
    m_selection.play.clear();
    m_selection.stop.clear();
    for (std::vector<Slot>& slots : m_slots)
    {
        for (Slot& slot : slots)
        {
            slot.reallocated = false;
        }
    }
}

void VoiceManager::submit(const AudioRequest& request)
{
    m_requests.push_back(request);
}

VoiceManager::CategoryConfig VoiceManager::categoryConfig(
    AudioCategory category)
{
    switch (category)
    {
    case AudioCategory::Footstep:
        return {footstepPriority, footstepDistance,
                footstepBudget, footstepInterval, footstepVolume};
    case AudioCategory::WorkImpact:
        return {workPriority, workDistance, workBudget, workInterval,
                workVolume};
    case AudioCategory::Swing:
        return {swingPriority, swingDistance, swingBudget, swingInterval,
                swingVolume};
    case AudioCategory::Impact:
        return {impactPriority, impactDistance, impactBudget, impactInterval,
                impactVolume};
    case AudioCategory::Death:
        return {deathPriority, deathDistance, deathBudget, deathInterval,
                deathVolume};
    case AudioCategory::UI:
    default:
        return {uiPriority, uiDistance, uiBudget, uiInterval, uiVolume};
    }
}

std::size_t VoiceManager::totalBudget()
{
    std::size_t total = 0;
    for (std::size_t category = 0;
         category <= static_cast<std::size_t>(AudioCategory::UI);
         ++category)
    {
        total += categoryConfig(
                     static_cast<AudioCategory>(category))
                     .voiceBudget;
    }
    return total;
}

const Selection& VoiceManager::resolveSelection(
    sf::Vector2f listenerPosition)
{
    const float now = m_clock.getElapsedTime().asSeconds();

    m_selection.play.clear();
    m_selection.stop.clear();
    const std::size_t requestCount = m_requests.size();
    if (requestCount == 0)
    {
        return m_selection;
    }

    // Score every candidate in this frame's batch.
    std::vector<Candidate> candidates;
    candidates.reserve(requestCount);
    for (const AudioRequest& request : m_requests)
    {
        const CategoryConfig config = categoryConfig(request.category);
        const float maxDistance = config.maxDistance;
        const float distance = std::hypot(
            request.position.x - listenerPosition.x,
            request.position.y - listenerPosition.y);

        float distanceGain = 1.0f;
        if (maxDistance > 0.0f)
        {
            distanceGain = std::max(
                0.0f,
                1.0f - distance / maxDistance);
        }
        const float score =
            (request.basePriority > 0.0f ? request.basePriority
                                         : config.basePriority) *
            distanceGain;
        AudioRequest ranked = request;
        if (ranked.clipSeconds <= 0.0f)
        {
            ranked.clipSeconds = unknownClipSeconds;
        }
        candidates.push_back(
            {ranked, score, distance, distanceGain});
    }

    // Category cooldown: drop spam before any slot is spent.
    std::vector<std::size_t> order;
    for (std::size_t index = 0; index < requestCount; ++index)
    {
        const AudioRequest& request = m_requests[index];
        const auto last = m_cooldown.find(
            CooldownKey{request.sourceId, request.category});
        const CategoryConfig config = categoryConfig(request.category);
        if (last != m_cooldown.end() &&
            now - last->second < config.minInterval)
        {
            continue;
        }
        order.push_back(index);
    }

    // Best-first: priority-scaled score, then nearer beats farther, then a
    // stable sourceId tie-break keeps the order deterministic.
    std::sort(
        order.begin(),
        order.end(),
        [&candidates](std::size_t left, std::size_t right)
        {
            const Candidate& a = candidates[left];
            const Candidate& b = candidates[right];
            if (a.score != b.score)
            {
                return a.score > b.score;
            }
            if (a.distance != b.distance)
            {
                return a.distance < b.distance;
            }
            return a.request.sourceId < b.request.sourceId;
        });

    allocate(order, candidates, now);
    return m_selection;
}

void VoiceManager::allocate(
    const std::vector<std::size_t>& order,
    const std::vector<Candidate>& candidates,
    float now)
{
    // A source may hold at most one slot per family. A slot whose previous
    // sound has finished is free for anyone this frame.
    std::vector<std::size_t> played;
    for (const std::size_t index : order)
    {
        const Candidate& candidate = candidates[index];
        const AudioCategory category = candidate.request.category;
        const std::size_t categoryIndex =
            static_cast<std::size_t>(category);
        std::vector<Slot>& slots = m_slots[categoryIndex];

        const bool alreadyMine =
            std::any_of(
                slots.begin(),
                slots.end(),
                [&](const Slot& slot)
                {
                    return slot.reallocated &&
                           slot.sourceId == candidate.request.sourceId;
                });
        if (alreadyMine)
        {
            continue;
        }

        // 1) Preferred reuse: the source's own slot. A re-trigger inside the
        // restart window is swallowed (let the previous clip ring) so the same
        // source never overlaps itself - the soft form of per-source ownership.
        std::size_t preferred = slots.size();
        for (std::size_t slotIndex = 0;
             slotIndex < slots.size();
             ++slotIndex)
        {
            const Slot& slot = slots[slotIndex];
            if (!slot.reallocated &&
                slot.sourceId == candidate.request.sourceId)
            {
                preferred = slotIndex;
                break;
            }
        }
        if (preferred < slots.size())
        {
            const Slot& slot = slots[preferred];
            if (slot.ringing(now) &&
                now - slot.startedAt <
                    slot.clipSeconds * restartFraction)
            {
                continue;
            }
            assignSlot(category, preferred, candidate, now);
            played.push_back(index);
            continue;
        }

        // 2) Idle slot: no sound of its own still ringing.
        std::size_t idle = slots.size();
        for (std::size_t slotIndex = 0;
             slotIndex < slots.size();
             ++slotIndex)
        {
            const Slot& slot = slots[slotIndex];
            if (!slot.reallocated && !slot.ringing(now))
            {
                idle = slotIndex;
                break;
            }
        }
        if (idle < slots.size())
        {
            assignSlot(category, idle, candidate, now);
            played.push_back(index);
            continue;
        }

        // 3) Steal: everyone rings, so evict the lowest-score audible voice -
        // but only for a better-ranked newcomer.
        std::size_t worst = slots.size();
        for (std::size_t slotIndex = 0;
             slotIndex < slots.size();
             ++slotIndex)
        {
            const Slot& slot = slots[slotIndex];
            if (slot.reallocated || !slot.ringing(now))
            {
                continue;
            }
            if (worst == slots.size() ||
                slot.score < slots[worst].score)
            {
                worst = slotIndex;
            }
        }
        if (worst < slots.size() &&
            candidate.score > slots[worst].score)
        {
            m_selection.stop.push_back(
                SlotStop{SlotRef{category, worst}});
            assignSlot(category, worst, candidate, now);
            played.push_back(index);
        }
    }

    recordSelection(played, now);
}

void VoiceManager::assignSlot(
    AudioCategory category,
    std::size_t slotIndex,
    const Candidate& candidate,
    float now)
{
    Slot& slot = m_slots[static_cast<std::size_t>(category)][slotIndex];
    slot.sourceId = candidate.request.sourceId;
    slot.clipSeconds = candidate.request.clipSeconds;
    slot.startedAt = now;
    slot.score = candidate.score;
    slot.request = candidate.request;
    slot.reallocated = true;
    m_selection.play.push_back(
        SlotPlay{
            SlotRef{category, slotIndex},
            candidate.request,
            candidate.distanceGain,
        });
}

void VoiceManager::recordSelection(
    const std::vector<std::size_t>& played,
    float now)
{
    for (const std::size_t index : played)
    {
        const AudioRequest& request = m_requests[index];
        m_cooldown[CooldownKey{request.sourceId, request.category}] = now;
    }
}

void VoiceManager::pruneCooldowns(
    const std::unordered_set<std::uint32_t>& aliveSources)
{
    for (auto it = m_cooldown.begin(); it != m_cooldown.end();)
    {
        if (!aliveSources.count(it->first.sourceId))
        {
            it = m_cooldown.erase(it);
        }
        else
        {
            ++it;
        }
    }
}
}
#pragma once

#include "../Entity/NavigationAgentComponent.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace Gameplay
{
struct PendingResourceRouteValidation
{
    EntityId target;
    std::vector<EntityId> attemptedTargets;
    NavigationAgentComponent probeAgent;
    sf::Vector2f startPosition;
    int startLevel = 0;
    std::optional<RampId> startRamp;

    [[nodiscard]] bool attempted(EntityId candidate) const
    {
        return std::find(
                   attemptedTargets.begin(),
                   attemptedTargets.end(),
                   candidate) != attemptedTargets.end();
    }
};

// Persistent across frames. Limits resource target acquisition to one pawn
// per frame (round-robin) and reserves each source to a bounded set of
// workers so the frame does not burst several identical A* searches onto the
// same resource.
struct ResourceAssignmentState
{
    // How many workers may gather from a single resource source.
    static constexpr std::size_t workersPerSource = 2;

    // Pawns waiting to acquire a new resource target, processed round-robin.
    std::vector<EntityId> pendingAcquisitions;
    std::size_t nextAcquisitionIndex = 0;
    // Reserved sources (keyed by .value), each holding up to workersPerSource
    // assigned workers.
    std::map<std::uint32_t, std::vector<EntityId>> sourceToWorker;
    // A worker may validate one candidate route before an order/reservation
    // is committed. The probe agent keeps candidate planning separate from
    // the worker's currently executable route; the resumable A* job remains
    // owned by Navigation::System.
    std::map<std::uint32_t, PendingResourceRouteValidation>
        pendingTargetValidations;

    void enqueue(EntityId worker)
    {
        if (!worker)
        {
            return;
        }
        if (std::find(
                pendingAcquisitions.begin(),
                pendingAcquisitions.end(),
                worker) == pendingAcquisitions.end())
        {
            pendingAcquisitions.push_back(worker);
        }
    }

    [[nodiscard]] std::optional<EntityId> takeNextPending()
    {
        if (pendingAcquisitions.empty())
        {
            return std::nullopt;
        }

        const std::size_t index =
            nextAcquisitionIndex % pendingAcquisitions.size();
        const EntityId worker = pendingAcquisitions[index];
        pendingAcquisitions.erase(
            pendingAcquisitions.begin() + index);
        nextAcquisitionIndex = pendingAcquisitions.empty()
                                   ? 0
                                   : index % pendingAcquisitions.size();
        return worker;
    }

    void releaseWorker(EntityId worker)
    {
        pendingTargetValidations.erase(worker.value);
        for (auto it = sourceToWorker.begin();
             it != sourceToWorker.end();)
        {
            std::vector<EntityId>& list = it->second;
            list.erase(
                std::remove(list.begin(), list.end(), worker),
                list.end());
            if (list.empty())
            {
                it = sourceToWorker.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    [[nodiscard]] PendingResourceRouteValidation* targetValidation(
        EntityId worker)
    {
        const auto found = pendingTargetValidations.find(worker.value);
        return found != pendingTargetValidations.end()
                   ? &found->second
                   : nullptr;
    }

    [[nodiscard]] const PendingResourceRouteValidation* targetValidation(
        EntityId worker) const
    {
        const auto found = pendingTargetValidations.find(worker.value);
        return found != pendingTargetValidations.end()
                   ? &found->second
                   : nullptr;
    }

    [[nodiscard]] bool isValidatingTarget(EntityId worker) const
    {
        return pendingTargetValidations.find(worker.value) !=
            pendingTargetValidations.end();
    }

    PendingResourceRouteValidation& beginTargetValidation(
        EntityId worker,
        EntityId target,
        const NavigationAgentComponent& sourceAgent,
        sf::Vector2f startPosition,
        int startLevel,
        std::optional<RampId> startRamp)
    {
        PendingResourceRouteValidation& validation =
            pendingTargetValidations[worker.value];
        validation.target = target;
        validation.probeAgent = sourceAgent;
        validation.probeAgent.clearRoute();
        validation.startPosition = startPosition;
        validation.startLevel = startLevel;
        validation.startRamp = startRamp;
        return validation;
    }

    void rejectValidationTarget(EntityId worker)
    {
        PendingResourceRouteValidation* validation =
            targetValidation(worker);
        if (!validation || !validation->target)
        {
            return;
        }
        if (!validation->attempted(validation->target))
        {
            validation->attemptedTargets.push_back(validation->target);
        }
        validation->target = {};
        validation->probeAgent.clearRoute();
    }

    void clearTargetValidation(EntityId worker)
    {
        pendingTargetValidations.erase(worker.value);
    }

    // True when `source` is already full and `worker` is not among the ones
    // assigned to it, so the worker must pick a different source.
    [[nodiscard]] bool reservedByOther(
        EntityId source,
        EntityId worker) const
    {
        const auto it = sourceToWorker.find(source.value);
        if (it == sourceToWorker.end())
        {
            return false;
        }
        const std::vector<EntityId>& list = it->second;
        if (list.size() < workersPerSource)
        {
            return false;
        }
        return std::find(list.begin(), list.end(), worker) ==
            list.end();
    }

    // The workers currently assigned to `source` (empty when none).
    [[nodiscard]] const std::vector<EntityId>& workersOnSource(
        EntityId source) const
    {
        static const std::vector<EntityId> empty;
        const auto it = sourceToWorker.find(source.value);
        return it != sourceToWorker.end() ? it->second : empty;
    }

    // Releases every reservation held on `source` (e.g. when it is depleted).
    void releaseSource(EntityId source)
    {
        sourceToWorker.erase(source.value);
    }

    void reserve(EntityId worker, EntityId source)
    {
        releaseWorker(worker);
        if (!source)
        {
            return;
        }
        std::vector<EntityId>& list = sourceToWorker[source.value];
        if (list.size() < workersPerSource &&
            std::find(list.begin(), list.end(), worker) ==
                list.end())
        {
            list.push_back(worker);
        }
    }
};
}

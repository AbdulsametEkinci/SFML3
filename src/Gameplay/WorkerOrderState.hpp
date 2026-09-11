#pragma once

#include "../World/ComponentRegistry.hpp"
#include "ResourceAssignmentState.hpp"
#include "WorkerAcquisitionQueue.hpp"

namespace Navigation { class System; }

namespace Gameplay
{
enum class WorkerOrderEnd { UserCommand, TargetLost, Completed, RouteFailed };

// Owns order teardown, including route jobs, reservations and queued acquisition.
class WorkerOrderTransitions
{
public:
    WorkerOrderTransitions(ComponentRegistry& components,
        ResourceAssignmentState& assignment, Navigation::System& navigation,
        Navigation::System& qualification, WorkerAcquisitionQueue& acquisitions)
        : m_components(components), m_assignment(assignment),
          m_navigation(navigation), m_qualification(qualification),
          m_acquisitions(acquisitions) {}

    void end(EntityId worker, WorkerOrderEnd reason) const;
    void replace(EntityId worker, AgentOrder order,
        WorkerOrderEnd reason = WorkerOrderEnd::UserCommand) const;

private:
    ComponentRegistry& m_components;
    ResourceAssignmentState& m_assignment;
    Navigation::System& m_navigation;
    Navigation::System& m_qualification;
    WorkerAcquisitionQueue& m_acquisitions;
};
}

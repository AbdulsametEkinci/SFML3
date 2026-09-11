#pragma once
#include "../World/EntityId.hpp"

namespace Gameplay
{
struct WorkerOrderExecutionContext;
// Dispatches an existing order. Acquisition and transitions have separate owners.
class WorkerOrderExecutor
{
public:
    void execute(EntityId workerId, WorkerOrderExecutionContext& context) const;
};
}

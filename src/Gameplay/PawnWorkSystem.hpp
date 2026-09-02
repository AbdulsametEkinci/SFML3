#pragma once

#include "WorkerOrderExecutor.hpp"

namespace Gameplay
{
class PawnWorkSystem
{
public:
    void collect(WorkerOrderExecutionContext& execution) const;
};
}

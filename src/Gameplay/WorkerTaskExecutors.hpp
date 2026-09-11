#pragma once
#include "../Entity/Order.hpp"

namespace Gameplay
{
struct WorkerOrderExecutionContext;
class GatherOrderExecutor
{
public:
    void execute(EntityId worker, const GatherResourceOrder& order,
                 WorkerOrderExecutionContext& context) const;
};
class ConstructionOrderExecutor
{
public:
    void execute(EntityId worker, const ConstructBuildingOrder& order,
                 WorkerOrderExecutionContext& context) const;
};
class DeliveryOrderExecutor
{
public:
    void execute(EntityId worker, const DeliverInventoryOrder& order,
                 WorkerOrderExecutionContext& context) const;
};
}

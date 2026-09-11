#pragma once

#include "ResourceKind.hpp"
#include "../World/EntityId.hpp"

#include <variant>

// Persistent autonomous-agent goals. Orders outlive one simulation frame and
// are translated by an AI/FSM system into transient gameplay intents.
struct GatherResourceOrder
{
    EntityId source;
    ResourceKind resource = ResourceKind::Wood;
};

struct DeliverInventoryOrder
{
    EntityId castle;
};

struct ConstructBuildingOrder
{
    EntityId building;
};

using AgentOrder = std::variant<
    GatherResourceOrder,
    DeliverInventoryOrder,
    ConstructBuildingOrder>;

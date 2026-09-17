#pragma once

#include <optional>
#include "../World/RampId.hpp"
#include "../World/RampTraversalDirection.hpp"

struct RampTraversalComponent
{
    std::optional<RampId> activeRampId;
    std::optional<RampTraversalDirection> direction;
};

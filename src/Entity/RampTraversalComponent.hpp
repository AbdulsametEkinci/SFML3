#pragma once

#include <optional>
#include "../World/RampId.hpp"

struct RampTraversalComponent
{
    std::optional<RampId> activeRampId;
};

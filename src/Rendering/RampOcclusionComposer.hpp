#pragma once

#include "RenderPlan.hpp"

namespace Rendering
{
class RampOcclusionComposer
{
public:
    void apply(RenderPlan& plan) const;
};
}

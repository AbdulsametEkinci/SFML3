#pragma once

#include "RenderPlan.hpp"

namespace MapRender
{
class RenderOrderPolicy
{
public:
    [[nodiscard]] bool packageDrawsBefore(const OccluderGroup* lhs, const OccluderGroup* rhs) const;
    [[nodiscard]] bool packageIsBetterOwner(
        const OccluderGroup& candidate,
        const OccluderGroup& current,
        int contextLevel) const;
    [[nodiscard]] bool drawCommandDrawsBefore(const DrawCommand& lhs, const DrawCommand& rhs) const;
    [[nodiscard]] bool packageCommandDrawsBefore(
        const PackageDrawCommand& lhs,
        const PackageDrawCommand& rhs) const;
};
}

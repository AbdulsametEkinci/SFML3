#include "RenderOrderPolicy.hpp"

namespace
{
int packageContextPriority(const OccluderGroup& package, int contextLevel)
{
    if (package.targetLevel == contextLevel)
    {
        return 0;
    }

    return package.targetLevel < contextLevel ? 1 : 2;
}

int commandKindPriority(MapRender::DrawCommandKind kind)
{
    switch (kind)
    {
    case MapRender::DrawCommandKind::Package:
        return 0;
    case MapRender::DrawCommandKind::StaticEntity:
        return 1;
    case MapRender::DrawCommandKind::DynamicEntity:
        return 2;
    }

    return 0;
}

int packageCommandKindPriority(MapRender::PackageDrawCommandKind kind)
{
    switch (kind)
    {
    case MapRender::PackageDrawCommandKind::Tile:
        return 0;
    case MapRender::PackageDrawCommandKind::StaticEntity:
        return 1;
    }

    return 0;
}
}

namespace MapRender
{
bool RenderOrderPolicy::packageDrawsBefore(const OccluderGroup* lhs, const OccluderGroup* rhs) const
{
    if (!lhs || !rhs)
    {
        return lhs < rhs;
    }

    if (lhs->sortY != rhs->sortY)
    {
        return lhs->sortY < rhs->sortY;
    }

    if (lhs->sourceLevel != rhs->sourceLevel)
    {
        return lhs->sourceLevel < rhs->sourceLevel;
    }

    return lhs->stableOrder < rhs->stableOrder;
}

bool RenderOrderPolicy::packageIsBetterOwner(
    const OccluderGroup& candidate,
    const OccluderGroup& current,
    int contextLevel) const
{
    const int candidatePriority = packageContextPriority(candidate, contextLevel);
    const int currentPriority = packageContextPriority(current, contextLevel);
    if (candidatePriority != currentPriority)
    {
        return candidatePriority < currentPriority;
    }

    if (candidatePriority == 1 && candidate.targetLevel != current.targetLevel)
    {
        return candidate.targetLevel > current.targetLevel;
    }

    if (candidatePriority == 2 && candidate.targetLevel != current.targetLevel)
    {
        return candidate.targetLevel < current.targetLevel;
    }

    if (candidate.targetLevel != current.targetLevel)
    {
        return candidate.targetLevel < current.targetLevel;
    }

    if (candidate.sourceLevel != current.sourceLevel)
    {
        return candidate.sourceLevel < current.sourceLevel;
    }

    if (candidate.sortY != current.sortY)
    {
        return candidate.sortY < current.sortY;
    }

    return candidate.stableOrder < current.stableOrder;
}

bool RenderOrderPolicy::drawCommandDrawsBefore(const DrawCommand& lhs, const DrawCommand& rhs) const
{
    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    const int lhsPriority = commandKindPriority(lhs.kind);
    const int rhsPriority = commandKindPriority(rhs.kind);
    if (lhsPriority != rhsPriority)
    {
        return lhsPriority < rhsPriority;
    }

    return lhs.stableOrder < rhs.stableOrder;
}

bool RenderOrderPolicy::packageCommandDrawsBefore(
    const PackageDrawCommand& lhs,
    const PackageDrawCommand& rhs) const
{
    if (lhs.level != rhs.level)
    {
        return lhs.level < rhs.level;
    }

    const int lhsPriority = packageCommandKindPriority(lhs.kind);
    const int rhsPriority = packageCommandKindPriority(rhs.kind);
    if (lhsPriority != rhsPriority)
    {
        return lhsPriority < rhsPriority;
    }

    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }

    return lhs.stableOrder < rhs.stableOrder;
}
}

#include "ResourceProfileCatalog.hpp"

namespace
{
const Gameplay::ResourceSourceProfile treeSource{
    {30.0f},
    {
        ResourceKind::Wood,
        10,
        {{32.0f, 16.0f}, {}},
    },
};

const Gameplay::WorkProfile lumberjackWork{
    PawnJob::Lumberjack,
    ResourceKind::Wood,
    512.0f,
    0.6f,
    10.0f,
};
}

namespace Gameplay
{
const ResourceSourceProfile* resourceSourceProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Tree1:
    case EntityKind::Tree2:
    case EntityKind::Tree3:
    case EntityKind::Tree4:
        return &treeSource;
    default:
        return nullptr;
    }
}

const WorkProfile* workProfile(PawnJob job)
{
    return job == PawnJob::Lumberjack
               ? &lumberjackWork
               : nullptr;
}
}

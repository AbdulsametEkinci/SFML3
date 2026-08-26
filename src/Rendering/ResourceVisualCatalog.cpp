#include "ResourceVisualCatalog.hpp"

namespace
{
const Rendering::DepletedResourceVisualDefinition stump1{
    EntityKind::Tree1,
    120001,
    "Stump_1",
    "Assets/Resources/Wood/Trees/Stump 1.png",
    {192, 256},
    {96.0f, 228.0f},
};
const Rendering::DepletedResourceVisualDefinition stump2{
    EntityKind::Tree2,
    120002,
    "Stump_2",
    "Assets/Resources/Wood/Trees/Stump 2.png",
    {192, 256},
    {96.0f, 232.0f},
};
const Rendering::DepletedResourceVisualDefinition stump3{
    EntityKind::Tree3,
    120003,
    "Stump_3",
    "Assets/Resources/Wood/Trees/Stump 3.png",
    {192, 256},
    {96.0f, 224.0f},
};
const Rendering::DepletedResourceVisualDefinition stump4{
    EntityKind::Tree4,
    120004,
    "Stump_4",
    "Assets/Resources/Wood/Trees/Stump 4.png",
    {192, 256},
    {96.0f, 224.0f},
};
}

namespace Rendering
{
const DepletedResourceVisualDefinition*
depletedResourceVisualDefinition(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Tree1:
        return &stump1;
    case EntityKind::Tree2:
        return &stump2;
    case EntityKind::Tree3:
        return &stump3;
    case EntityKind::Tree4:
        return &stump4;
    default:
        return nullptr;
    }
}
}

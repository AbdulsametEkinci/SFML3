#pragma once

#include "../Entity/EntityKind.hpp"

#include <string_view>

namespace LdtkEntitySemantics
{
inline EntityKind kindFromIdentifier(std::string_view identifier)
{
    if (identifier == "Hero")
    {
        return EntityKind::Hero;
    }
    if (identifier == "AI_Unit")
    {
        return EntityKind::AiUnit;
    }
    if (identifier == "Sheep")
    {
        return EntityKind::Sheep;
    }
    if (identifier == "Tree")
    {
        return EntityKind::Tree;
    }
    if (identifier == "Tree7")
    {
        return EntityKind::Tree7;
    }
    if (identifier == "Castle")
    {
        return EntityKind::Castle;
    }
    if (identifier == "Ramp")
    {
        return EntityKind::RampRight;
    }
    if (identifier == "Ramp_")
    {
        return EntityKind::RampLeft;
    }
    return EntityKind::Unknown;
}
}

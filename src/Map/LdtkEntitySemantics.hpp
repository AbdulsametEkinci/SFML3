#pragma once

#include <string_view>

namespace LdtkEntitySemantics
{
inline bool isRamp(std::string_view identifier)
{
    return identifier == "Ramp" || identifier == "Ramp_";
}

inline bool isLeftRamp(std::string_view identifier)
{
    return identifier == "Ramp_";
}
}

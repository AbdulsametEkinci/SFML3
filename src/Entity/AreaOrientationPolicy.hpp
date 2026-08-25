#pragma once

// Describes how entity-local gameplay geometry derives its world orientation.
// Authored masks currently support Fixed and MirrorHorizontal; procedural
// attacks use the two directional policies.
enum class AreaOrientationPolicy
{
    Fixed,
    MirrorHorizontal,
    HorizontalTwoWay,
    EightWay,
};

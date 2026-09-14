#pragma once

#include "../Entity/FactionComponent.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Rendering
{
struct FactionTexturePathRule
{
    PlayerColor color = PlayerColor::Blue;
    std::string source;
    std::string replacement;
};

// Maps the authored Blue texture roots onto another faction's equivalent
// asset roots. Geometry, animation timing and slicing remain shared.
[[nodiscard]] std::optional<std::string> factionTextureVariantPath(
    std::string_view authoredPath,
    PlayerColor color,
    const std::vector<FactionTexturePathRule>& rules);
}

#include "FactionVisualCatalog.hpp"

namespace Rendering
{
std::optional<std::string> factionTextureVariantPath(
    std::string_view authoredPath,
    PlayerColor color,
    const std::vector<FactionTexturePathRule>& rules)
{
    for (const FactionTexturePathRule& rule : rules)
    {
        if (rule.color != color)
        {
            continue;
        }
        const std::size_t offset = authoredPath.find(rule.source);
        if (offset == std::string_view::npos)
        {
            continue;
        }

        std::string result(authoredPath);
        result.replace(offset, rule.source.size(), rule.replacement);
        return result;
    }
    return std::nullopt;
}
}

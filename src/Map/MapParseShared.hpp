#pragma once

#include "../Utility/SimpleJson.hpp"

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>

namespace MapParse
{

[[nodiscard]] inline std::string toLower(std::string value)
{
    for (char& c : value)
    {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return value;
}

[[nodiscard]] inline bool startsWith(
    const std::string& value,
    const std::string& prefix)
{
    return value.size() >= prefix.size() &&
           std::equal(prefix.begin(), prefix.end(), value.begin());
}

[[nodiscard]] inline bool contains(
    const std::string& value,
    const std::string& needle)
{
    return value.find(needle) != std::string::npos;
}

[[nodiscard]] inline bool parseLevelIndex(
    const std::string& identifier,
    int& outIndex)
{
    constexpr const char* prefix = "Level_";
    if (!startsWith(identifier, prefix))
    {
        return false;
    }

    const std::string suffix =
        identifier.substr(std::char_traits<char>::length(prefix));
    if (suffix.empty())
    {
        return false;
    }

    for (char c : suffix)
    {
        if (!std::isdigit(static_cast<unsigned char>(c)))
        {
            return false;
        }
    }

    outIndex = std::stoi(suffix);
    return true;
}

[[nodiscard]] inline sf::Vector2f arrayVector2f(
    const SimpleJson::Value& value,
    sf::Vector2f fallback = {})
{
    const auto& array = value.asArray();
    if (array.size() < 2)
    {
        return fallback;
    }
    return {
        static_cast<float>(array[0].asDouble(fallback.x)),
        static_cast<float>(array[1].asDouble(fallback.y)),
    };
}

// LDtk exports layer instances front-to-back, so the gameplay level for a
// non-terrain layer is the first Level_N layer behind it in the stack.
[[nodiscard]] inline int inferLayerLevelFromStack(
    const SimpleJson::Value::Array& layerInstances,
    std::size_t layerIndex)
{
    for (std::size_t i = layerIndex + 1; i < layerInstances.size(); ++i)
    {
        int levelIndex = 0;
        if (parseLevelIndex(
                layerInstances[i].get("__identifier").asString(),
                levelIndex))
        {
            return levelIndex;
        }
    }

    for (std::size_t i = layerIndex; i > 0; --i)
    {
        int levelIndex = 0;
        if (parseLevelIndex(
                layerInstances[i - 1].get("__identifier").asString(),
                levelIndex))
        {
            return levelIndex;
        }
    }

    return 0;
}

}

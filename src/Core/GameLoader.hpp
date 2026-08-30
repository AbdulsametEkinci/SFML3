#pragma once

#include "../Bootstrap/WorldBootstrap.hpp"

#include <filesystem>

// Owns the authored-source-to-runtime bootstrap chain. It produces the whole
// WorldBootstrapResult so the session and presenter can consume world and
// render scene without the loader stripping lifetime away from the world.
class GameLoader
{
public:
    [[nodiscard]] bool loadWorld(
        const std::filesystem::path& mapPath,
        Bootstrap::WorldBootstrapResult& outResult);
};
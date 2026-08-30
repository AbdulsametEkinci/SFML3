#pragma once

#include "../Entity/EntityKind.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <filesystem>
#include <string>
#include <vector>

enum class AuthoredRenderLayerRole
{
    Tiles,
    Terrain,
    OnRamp,
    ShorelineFoam,
};

struct AuthoredTilesetDto
{
    int uid = -1;
    std::string identifier;
    std::string resolvedPath;
    sf::Vector2i pixelSize;
};

struct AuthoredRenderTileDto
{
    sf::IntRect sourceRect;
    sf::Vector2f position;
};

struct AuthoredRenderLayerDto
{
    AuthoredRenderLayerRole role = AuthoredRenderLayerRole::Tiles;
    int level = 0;
    int tilesetUid = -1;
    int tileSize = 0;
    sf::Vector2i sourceOrigin;
    sf::Vector2f layerOffset;
    std::vector<AuthoredRenderTileDto> tiles;
};

struct AuthoredEntityVisualDto
{
    std::string sourceInstanceId;
    EntityKind kind = EntityKind::Unknown;
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
};

// Typed rendering authoring produced by the LDtk adapter. Rendering consumes
// this data without knowing JSON fields, LDtk identifiers, or source paths.
struct AuthoredRenderData
{
    int pixelWidth = 0;
    int pixelHeight = 0;
    std::filesystem::path assetRoot;
    std::vector<AuthoredTilesetDto> tilesets;
    std::vector<AuthoredRenderLayerDto> layers;
    std::vector<AuthoredEntityVisualDto> entityPrototypes;
    std::vector<AuthoredEntityVisualDto> entityInstances;
};

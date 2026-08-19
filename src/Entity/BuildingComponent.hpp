#pragma once

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>

struct BuildingComponentDefinition
{
    // The construction footprint is authored relative to the entity pivot.
    sf::FloatRect footprint;
    float interactionDistance = 0.0f;
    float previewOpacity = 0.3f;
    bool startsConstructed = false;
    float placementCursorHeight = 96.0f;
};

class BuildingComponent
{
public:
    explicit BuildingComponent(const BuildingComponentDefinition& definition)
        : m_footprint(definition.footprint),
          m_interactionDistance(
              std::max(definition.interactionDistance, 0.0f)),
          m_previewOpacity(
              std::clamp(definition.previewOpacity, 0.0f, 1.0f)),
          m_constructed(definition.startsConstructed),
          m_placementCursorHeight(
              std::max(definition.placementCursorHeight, 0.0f))
    {
    }

    [[nodiscard]] const sf::FloatRect& footprint() const
    {
        return m_footprint;
    }

    [[nodiscard]] float interactionDistance() const
    {
        return m_interactionDistance;
    }

    [[nodiscard]] float previewOpacity() const
    {
        return m_previewOpacity;
    }

    [[nodiscard]] bool isConstructed() const
    {
        return m_constructed;
    }

    [[nodiscard]] float placementCursorHeight() const
    {
        return m_placementCursorHeight;
    }

    void completeConstruction()
    {
        m_constructed = true;
    }

private:
    sf::FloatRect m_footprint;
    float m_interactionDistance = 0.0f;
    float m_previewOpacity = 0.3f;
    bool m_constructed = false;
    float m_placementCursorHeight = 96.0f;
};

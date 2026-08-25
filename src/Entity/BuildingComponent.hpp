#pragma once

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>

struct BuildingComponentDefinition
{
    // Semantic placement rectangle relative to the entity pivot. Gameplay
    // validates this area and presentation derives the corner cursors from it.
    sf::FloatRect placementBounds;
    float interactionDistance = 0.0f;
    float previewOpacity = 0.3f;
    bool startsConstructed = false;
};

class BuildingComponent
{
public:
    explicit BuildingComponent(const BuildingComponentDefinition& definition)
        : m_placementBounds(definition.placementBounds),
          m_interactionDistance(
              std::max(definition.interactionDistance, 0.0f)),
          m_previewOpacity(
              std::clamp(definition.previewOpacity, 0.0f, 1.0f)),
          m_constructed(definition.startsConstructed)
    {
    }

    [[nodiscard]] const sf::FloatRect& placementBounds() const
    {
        return m_placementBounds;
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

    void completeConstruction()
    {
        m_constructed = true;
    }

private:
    sf::FloatRect m_placementBounds;
    float m_interactionDistance = 0.0f;
    float m_previewOpacity = 0.3f;
    bool m_constructed = false;
};

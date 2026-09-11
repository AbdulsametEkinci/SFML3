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
    float constructionDuration = 10.0f;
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
          m_constructionDuration(
              std::max(definition.constructionDuration, 0.01f)),
          m_constructionElapsed(
              definition.startsConstructed
                  ? m_constructionDuration
                  : 0.0f)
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
        return m_constructionElapsed >= m_constructionDuration;
    }

    [[nodiscard]] float constructionProgress() const
    {
        return std::clamp(
            m_constructionElapsed / m_constructionDuration,
            0.0f,
            1.0f);
    }

    void beginConstruction()
    {
        m_constructionElapsed = 0.0f;
    }

    void advanceConstruction(float dt)
    {
        m_constructionElapsed = std::min(
            m_constructionElapsed + std::max(dt, 0.0f),
            m_constructionDuration);
    }

    void completeConstruction()
    {
        m_constructionElapsed = m_constructionDuration;
    }

private:
    sf::FloatRect m_placementBounds;
    float m_interactionDistance = 0.0f;
    float m_previewOpacity = 0.3f;
    float m_constructionDuration = 10.0f;
    float m_constructionElapsed = 0.0f;
};

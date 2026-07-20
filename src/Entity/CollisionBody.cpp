#include "CollisionBody.hpp"

namespace
{
sf::FloatRect scaledRect(const sf::FloatRect& rect, sf::Vector2f scale)
{
    return {
        {rect.position.x * scale.x, rect.position.y * scale.y},
        {rect.size.x * scale.x, rect.size.y * scale.y},
    };
}
}

CollisionBody::CollisionBody(CollisionShape shape, sf::FloatRect localRect, sf::Vector2f scale)
    : m_shape(shape),
      m_localRect(scaledRect(localRect, scale))
{
}

sf::FloatRect CollisionBody::worldRect(sf::Vector2f position) const
{
    return {
        {position.x + m_localRect.position.x, position.y + m_localRect.position.y},
        m_localRect.size,
    };
}

CollisionShape CollisionBody::shape() const
{
    return m_shape;
}

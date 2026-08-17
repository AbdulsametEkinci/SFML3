#pragma once

#include "../Map/MapRuntime.hpp"

#include <optional>

namespace RampGeometryQueries
{
[[nodiscard]] sf::Vector2f midpoint(const LineSegment& segment);

[[nodiscard]] bool containsCorridorPoint(
    const RampGeometry& ramp,
    sf::Vector2f point);

[[nodiscard]] bool containsOverridePoint(
    const RampGeometry& ramp,
    sf::Vector2f point);

[[nodiscard]] bool crossesInto(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f from,
    sf::Vector2f to);

[[nodiscard]] bool movesToward(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f from,
    sf::Vector2f to);

[[nodiscard]] bool isOutsideThrough(
    const LineSegment& portal,
    sf::Vector2f interiorPoint,
    sf::Vector2f point);

[[nodiscard]] bool segmentIntersectsEllipse(
    const LineSegment& segment,
    sf::Vector2f center,
    sf::Vector2f radii);

[[nodiscard]] std::optional<sf::Vector2f> pushEllipseOutOfSegment(
    const LineSegment& segment,
    sf::Vector2f center,
    sf::Vector2f radii,
    sf::Vector2f preferredSidePoint);
}

#pragma once

#include "../Rendering/AsepriteAnimationValidation.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"

#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>

namespace UI
{
struct ResourceCounterProfile
{
    SpriteWidget paper;
    SpriteWidget icon;
    std::optional<Rendering::AsepriteAnimationId> iconAnimation;
    std::array<SpriteWidget, 2> valueBackground;
    TextWidget valueText;
};

struct ResourceHudProfile
{
    sf::Vector2f screenOffset;
    std::array<ResourceCounterProfile, 3> counters;
};

[[nodiscard]] const ResourceHudProfile& resourceHudProfile();
}

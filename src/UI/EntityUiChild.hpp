#pragma once

#include "HorizontalThreeSlice.hpp"
#include "ProgressBar.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

namespace UI
{
// Per-entity dynamic state that children read at draw time. Populated from
// component data by the snapshot builder (or directly by the planner).
struct EntityUiChildContext
{
    sf::Vector2f position;
    std::optional<float> normalizedHealth;
    bool isUnconstructedBuilding = false;
    bool showPawnTools = false;
    bool showBuildingMenu = false;
    std::optional<PawnJob> pawnJob;
};

// Bundles every renderer an EntityUiChild may need. Owned by WorldUiRenderer
// (or eventually by the render pipeline). Children never own renderers.
struct UiRenderers
{
    HorizontalThreeSliceRenderer threeSlice;
    ProgressBarRenderer progressBar;
    SpriteWidgetRenderer sprite;
    TextRenderer text;
};

// Abstract interface for a UI element anchored to an entity's world position.
// Concrete types live in UI/ and are assembled into EntityVisual via profiles.
// The rendering system calls draw() without knowing the concrete type (DI).
class EntityUiChild
{
public:
    virtual ~EntityUiChild() = default;
    virtual void draw(
        sf::RenderTarget& target,
        const UiAssets& assets,
        const UiRenderers& renderers,
        const sf::Font& font,
        const EntityUiChildContext& ctx) const = 0;
};
}

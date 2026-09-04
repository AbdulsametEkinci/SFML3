#pragma once

#include "../Entity/PawnComponent.hpp"
#include "../World/EntityId.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

namespace UI
{
// Per-instance state passed to a UiControl at hit-test time. Carries the
// owning entity's id and position (the controls are anchored to the entity
// pivot) plus the visibility flags that gate whether the control is currently
// available.
struct UiControlState
{
    EntityId entityId;
    sf::Vector2f anchorPosition{0.0f, 0.0f};
    bool selected = false;
    bool showPawnTools = false;
    bool showBuildingMenu = false;
    std::optional<PawnJob> pawnJob;
};

// World-space interaction shape attached to an entity prefab — the Unity
// Collider2D / raycast analogue, distinct from screen-space UI Button.
//
// Unity analogy:
//   UI Button  -> Screen UI, handled by the EventSystem (GraphicRaycaster).
//                 In this codebase that is UI::Button / MainMenuScreen, a
//                 separate system that this interface does not cover.
//   Collider2D -> World GameObject, hit via raycast. That is this interface:
//                 a rectangular region anchored to an entity that answers
//                 "is this world point on me, and for this instance state am I
//                 enabled?" and resolves to a WorldUiAction via a subclass.
//
// Following the Unity guidance the interaction shape is NOT the collision
// shape: a pawn's collision box (who may a unit overlap) can differ from its
// interaction region (where the mouse selects it), so these stay independent.
class UiControl
{
public:
    virtual ~UiControl() = default;

    // Whether this control is available for the given instance state (hidden
    // or gated controls return false and take no hits).
    [[nodiscard]] virtual bool isEnabled(
        const UiControlState& state) const = 0;

    // The world-space rectangle this control occupies for the given instance
    // state (used for hit testing / cursor previews / debug).
    [[nodiscard]] virtual sf::FloatRect bounds(
        const UiControlState& state) const = 0;

    // Whether worldPoint lands on this control for the given instance state.
    [[nodiscard]] virtual bool contains(
        sf::Vector2f worldPoint,
        const UiControlState& state) const = 0;
};
}

# UI architecture

This document defines the dependency rules for the runtime UI. LDtk menu
levels are visual authoring references; they are not runtime scene graphs.

## Current layers

### Layout

`LayoutTransform` owns only placement: anchor, pivot, and uniform scale.
`LayoutBox` adds an authored logical size for elements that need a rectangle,
such as text and hit targets. Content renderers resolve their natural size
through the same layout functions.

No content type should invent another anchor/pivot implementation.

### Visual definitions

`SpriteWidget`, `TextWidget`, `HorizontalThreeSliceWidget`,
`NineSliceWidget`, and `ProgressBarWidget` are render descriptions. They do
not read keyboard input, mutate gameplay, or own textures.

`TextWidget` is deliberately not named `AnchoredText`: anchoring is a layout
feature shared by every visual, while text owns only content and text style.

### Interaction

`Button` is a pointer interaction state machine. It owns a hit rectangle and
Idle/Hovered/Pressed/Disabled state, but it does not own or draw a sprite.
`ButtonColorPalette` is one optional presentation of that state.

This keeps input behavior reusable with a sprite, text, nine-slice panel, or
any later composite visual.

### Assets

`UiSkinRegistry` is immutable flyweight metadata. `UiTextureCache` owns loaded
textures. `UiAssets` is the typed facade used by screens and renderers, so
callers cannot accidentally resolve a sprite as a nine-slice or coordinate
the two stores themselves.

### Composition

`MainMenuScreen` composes visual definitions and button behavior.
`ScreenUi` owns the logical 1280x720 UI view and routes pointer input to the
active screen. `WorldUiRenderer` consumes `WorldUiViewModel`, an immutable
per-frame projection, and draws world-space UI without reading the gameplay
registry. `WorldUiInteraction` hit-tests the same immutable projection in
world coordinates and emits typed UI actions; it never mutates an entity.

## Dependency rules

Allowed:

```text
Application -> ScreenUi
UI screen -> UI layout / widgets / assets
WorldUi renderer -> immutable WorldUiViewModel
UI profile catalog -> EntityKind
```

Forbidden:

```text
Entity / gameplay component -> UI widget
Entity prefab -> UI profile
Button -> texture or gameplay command
Text / sprite renderer -> entity or game manager
LDtk gameplay loader -> runtime menu composition
```

Entity UI profiles therefore live in `src/UI/EntityUiProfile.cpp`, not in the
entity prefab catalog.

## Logic and UI communication

Use one-way data flow rather than allowing UI to call `GameManager` directly:

```text
SFML event
  -> ScreenUi / Button
  -> UiAction queue
  -> ApplicationController
  -> gameplay command or scene transition

Domain state
  -> read-only UiViewModel snapshot
  -> ScreenUi / WorldUiRenderer / WorldUiInteraction
  -> render descriptions
```

World-space pointer input follows the camera view explicitly:

```text
SFML mouse pixel
  -> screen UI gets first chance to consume it
  -> mapPixelToCoords(pixel, WorldCamera::view)
  -> WorldUiInteraction + WorldUiViewModel
  -> typed world-UI action
  -> gameplay intent queue
  -> simulation system
```

Selection and tool assignment therefore remain gameplay/session state while
sprite bounds and clickable UI rectangles remain UI profile data.
Pawn selection and tool-palette visibility are separate session values: a
successful job assignment closes the palette without discarding the selected
Pawn.

The Pawn and Tool instances in LDtk are authoring references for this profile.
Only Pawn has runtime entity semantics; Tool instances describe the palette's
source rectangles, anchors, and hit areas and are excluded from world spawning
and rendering. `ScreenUi` owns both software cursor skins and selects
`Cursor02` whenever either screen UI or world UI reports a clickable hover.

Suggested contracts:

```cpp
enum class UiActionType
{
    Play,
    ReturnToMainMenu,
    Quit,
    ToggleMusic,
    Build,
    TrainUnit,
};

struct UiAction
{
    UiActionType type;
    // Add a small typed payload only when an action needs one.
};

struct GameHudViewModel
{
    float heroHealthRatio = 0.0f;
    // Currency, selection, build state, and cooldowns can follow.
};
```

The application controller consumes actions. UI consumes view models. Neither
side stores a pointer to the other.

`ScreenUiEventResult` is currently translated to an `ApplicationAction` by
`GameApplication`, and `ApplicationController` owns scene transitions.
`WorldUiRenderer` still performs the temporary entity-to-visual mapping.

## Remaining project-wide debt

- `GameManager` is currently the loading/presentation facade. Simulation state
  and update order have moved to `GameWorld`, `GameSession`, and
  `SimulationPipeline`.
- `WorldUiRenderer` still queries `EntityRegistry` directly instead of receiving
  a prepared world-UI view model.
- Entity defaults are split into world, gameplay, physics, rendering, and UI
  catalogs. The remaining cross-domain assembly in `EntityFactory` will move
  behind the LDtk-to-runtime bootstrap boundary in the next refactor phase.
- The remaining UI boundary work is to replace direct registry reads with
  immutable world-UI view models and to generalize typed UI actions when HUD
  gameplay actions are introduced.

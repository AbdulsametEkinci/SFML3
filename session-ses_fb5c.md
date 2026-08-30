# New session - 2026-08-28T21:12:20.487Z

**Session ID:** ses_fb5c896f8ffeyTaq9mAvmTLkxu
**Created:** 8/29/2026, 12:12:20 AM
**Updated:** 8/29/2026, 12:27:44 AM

---

## User

hi

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.0s)

Hi

---

## User

Perform a deep, read-only senior-level codebase audit of this entire repository.

IMPORTANT:

* Do NOT modify any files.
* Do NOT create files.
* Do NOT refactor anything.
* Do NOT "fix" issues.
* Do NOT give generic C++/SFML advice.
* Analyze the ACTUAL implementation by reading the source code.
* Follow relationships and call flows across files.
* If something cannot be verified from the code, explicitly say so.
* Do not judge architecture based only on filenames.

The project is a C++17 game using SFML 3.

The project currently contains systems including, but not necessarily limited to:

* Resource management / resource system
* Rendering
* Collision detection
* Pathfinding
* Player/enemy gameplay
* Basic attack system
* Attack range
* Interaction range
* Game/world logic
* Input handling
* Game loop
* Asset management

Your task is to perform a comprehensive software-engineering and game-engine architecture audit.

==================================================

1. REPOSITORY & ARCHITECTURE DISCOVERY
   ==================================================

First understand the repository completely.

Inspect:

* Directory structure
* CMake configuration
* C++17 configuration
* SFML 3 configuration
* Source/header organization
* Entry points
* Major subsystems
* Resource system
* Rendering system
* Collision system
* Pathfinding system
* Gameplay systems
* Input system
* Entity/player/enemy systems
* Attack/interaction systems
* Any managers, controllers, utilities, or global systems

Build a mental model of the entire architecture before evaluating it.

Explain the architecture in terms of actual code, not filenames.

==================================================
2. CLASS-BY-CLASS OOP AUDIT
===========================

For every important class, analyze:

* Single Responsibility
* Public interface
* Private implementation
* Member variables
* Ownership
* Lifetime
* Dependencies
* Constructors/destructors
* Copy/move behavior
* References
* Raw pointers
* Smart pointers
* Inheritance
* Virtual functions
* Composition
* Aggregation
* Coupling
* Cohesion

For each major class answer:

1. What is this class actually responsible for?
2. Does it have more than one reason to change?
3. Does it know too much about other systems?
4. Does it depend on concrete implementations unnecessarily?
5. Is its public API too large?
6. Does it expose implementation details?
7. Is ownership clear?
8. Is its lifetime safe?
9. Is it doing work that belongs somewhere else?

Identify classes that are becoming "God Objects".

==================================================
3. SOLID ANALYSIS
=================

Perform a real SOLID audit.

For each principle:

### S — Single Responsibility Principle

Find concrete classes/functions that violate SRP.

Explain:

* what responsibilities are mixed
* why this creates maintenance problems
* what separate responsibilities are involved

### O — Open/Closed Principle

Identify places where adding a new gameplay feature requires modifying existing classes instead of extending behavior cleanly.

### L — Liskov Substitution Principle

Inspect inheritance hierarchies.

Look for:

* broken substitutability
* incorrect overrides
* inheritance used where composition would be better
* base classes containing behavior that does not apply to all subclasses

### I — Interface Segregation Principle

Identify overly large interfaces/base classes.

### D — Dependency Inversion Principle

Inspect dependencies between:

* gameplay
* rendering
* collision
* pathfinding
* resource management
* SFML
* input

Identify where high-level gameplay logic is directly coupled to low-level implementation details.

For every SOLID issue:

* cite the relevant class/function
* explain the actual problem
* rate severity
* suggest the architectural direction, but DO NOT implement it

==================================================
4. OOP DESIGN QUALITY
=====================

Evaluate whether OOP is being used effectively.

Analyze:

* Encapsulation
* Abstraction
* Polymorphism
* Composition vs inheritance
* Information hiding
* Responsibility allocation
* Mutable state
* State ownership
* Dependency direction

Look for:

* excessive getters/setters
* data classes with logic elsewhere
* behaviorless classes
* unnecessary inheritance
* unnecessary abstraction
* unnecessary interfaces
* excessive manager classes
* singleton abuse
* static/global state
* service locator patterns
* hidden dependencies

Distinguish between:

* genuinely useful abstraction
* accidental complexity
* premature abstraction

==================================================
5. COUPLING & COHESION
======================

Analyze the dependency graph.

Identify:

* Highly coupled classes
* Circular dependencies
* Include dependency problems
* Systems that know too much about each other
* Low-cohesion classes
* High fan-in components
* High fan-out components
* Central bottlenecks

Pay special attention to dependencies between:

Game
World
Entities
Player
Enemies
Rendering
Collision
Pathfinding
Resources
Input
Attack
Interaction

Explain the direction of dependencies.

If possible, provide a conceptual dependency graph.

==================================================
6. RESOURCE SYSTEM AUDIT
========================

Deeply inspect the resource system.

Analyze:

* Texture ownership
* Font ownership
* Sound ownership
* Resource lifetime
* Loading
* Caching
* Lookup
* Duplicate resources
* Resource unloading
* Missing-resource behavior
* Error handling
* Paths
* Relative vs absolute paths
* Copying of expensive resources
* Pointer/reference safety
* Lifetime guarantees

Determine whether the resource system is actually an abstraction or simply a global asset container.

Look for:

* hidden global state
* dangling references
* invalid resource access
* unnecessary copies
* unclear ownership
* resource lifetime bugs

==================================================
7. RENDERING SYSTEM AUDIT
=========================

Analyze the rendering architecture.

Determine:

* Who owns the SFML window?
* Who decides what gets rendered?
* Who owns renderable state?
* How are sprites/textures connected?
* How are transforms handled?
* Is rendering coupled to gameplay logic?
* Does gameplay know too much about SFML?
* Are rendering responsibilities separated from simulation?

Analyze:

* draw ordering
* render responsibility
* camera/view handling
* sprite management
* animation if present
* batching if relevant
* unnecessary draw calls
* state synchronization

Identify architectural problems, not merely micro-optimizations.

==================================================
8. COLLISION SYSTEM AUDIT
=========================

Analyze the collision system in detail.

Determine:

* What objects participate in collision?
* Where collision data lives?
* Who performs collision detection?
* Who resolves collision?
* Who owns collision state?
* Are collision rules centralized or scattered?

Analyze whether collision is coupled unnecessarily to:

* Player
* Enemy
* Rendering
* SFML
* World
* Physics/gameplay

Look for:

* duplicated collision logic
* inconsistent coordinate systems
* incorrect ownership
* hidden assumptions
* O(n²) behavior where relevant
* poor separation between detection and response

==================================================
9. PATHFINDING SYSTEM AUDIT
===========================

Analyze the pathfinding implementation.

Determine:

* Algorithm used
* Graph/grid representation
* Node ownership
* Path ownership
* Who requests paths?
* Who consumes paths?
* How often pathfinding runs?
* Whether pathfinding is coupled to entities
* Whether world/collision data is directly exposed

Analyze:

* algorithmic complexity
* memory usage
* unnecessary recalculation
* stale paths
* coupling
* abstraction quality
* extensibility

Determine whether the pathfinding system has a clean boundary from gameplay.

==================================================
10. ATTACK SYSTEM AUDIT
=======================

Analyze the attack implementation.

The game currently has basic attacks and concepts such as:

* Attack range
* Interaction range
* Target detection
* Attack execution

Trace the complete flow:

Input
→ Player
→ Attack request
→ Target detection
→ Range check
→ Attack execution
→ Damage/effect
→ Target state change

Use the actual implementation.

Determine:

* Where attack responsibility lives
* Whether Player knows too much
* Whether attack logic is reusable
* Whether attack range is represented correctly
* Whether interaction range and attack range are properly separated
* Whether target selection is coupled to rendering/collision
* Whether attack behavior can scale to multiple attack types

Identify architectural weaknesses that will become painful when adding:

* melee attacks
* ranged attacks
* abilities
* cooldowns
* animations
* damage types
* status effects
* multiple enemy types

Do NOT redesign it yet. Audit the current design.

==================================================
11. INTERACTION SYSTEM AUDIT
============================

Analyze interaction range and interaction logic.

Trace:

Player
→ nearby object detection
→ interaction range
→ interaction decision
→ interaction execution

Determine:

* Who owns interaction logic?
* Is range detection reusable?
* Is interaction tightly coupled to Player?
* Can different interactable objects be supported cleanly?
* Are interactions polymorphic or hardcoded?
* Are interaction rules mixed with input handling?

==================================================
12. GAME LOOP & SOFTWARE FLOW
=============================

Trace the real runtime flow.

Analyze:

Initialization
→ Resource loading
→ World creation
→ Entity creation
→ Main loop
→ Input
→ Update
→ Collision
→ Pathfinding
→ Gameplay
→ Attack/Interaction
→ Rendering
→ Shutdown

Use actual class/function names.

Determine whether the order of operations is correct.

Identify:

* hidden side effects
* systems modifying each other's state
* update-order dependencies
* frame-order assumptions
* circular logic
* responsibilities incorrectly placed inside the main loop

==================================================
13. CLEAN CODE AUDIT
====================

Evaluate:

* Naming
* Function size
* Class size
* File size
* Nesting
* Duplication
* Magic numbers
* Magic strings
* Comments
* Error handling
* Const correctness
* Parameter counts
* Boolean flags
* Mutable state
* Early returns
* Control flow
* Header hygiene
* Include hygiene
* Forward declarations
* Namespace usage
* C++17 idioms

Identify code that is:

* difficult to read
* difficult to test
* difficult to extend
* misleading
* unnecessarily complex

Do not recommend style changes merely because of personal preference.

Focus on maintainability.

==================================================
14. C++17 QUALITY & MEMORY SAFETY
=================================

Perform a C++-specific audit.

Look for:

* RAII violations
* Raw owning pointers
* Dangling pointers/references
* Lifetime bugs
* Use-after-free risks
* Nullability issues
* Incorrect ownership
* Unnecessary copies
* Missing move semantics where relevant
* Object slicing
* Incorrect virtual destructors
* const correctness problems
* mutable state
* static initialization problems
* undefined behavior
* iterator/reference invalidation
* accidental expensive copies
* incorrect STL usage

Separate:

* correctness bugs
* maintainability issues
* performance issues

Do not invent bugs. Explain the code path that creates the risk.

==================================================
15. GAME ARCHITECTURE QUALITY
=============================

Evaluate the architecture specifically as a game codebase.

Analyze whether the current architecture will scale when the game gains:

* More entity types
* More enemies
* More weapons
* More attacks
* More interactions
* More maps
* More resources
* More AI behavior
* More gameplay states
* UI
* animations
* audio
* save/load

Identify architectural "future pain points".

Distinguish between:

* problems that should be fixed now
* problems that are acceptable at current project scale
* problems that will become important later

==================================================
16. PERFORMANCE AUDIT
=====================

Do not micro-optimize unnecessarily.

Look for actual architectural performance risks:

* O(n²) loops
* repeated pathfinding
* repeated resource lookup
* unnecessary allocations
* unnecessary copies
* excessive SFML draw calls
* repeated collision checks
* expensive work inside the frame loop
* unnecessary filesystem access
* cache-unfriendly structures where relevant

For each issue explain:

* complexity
* expected impact
* whether it matters at the current project scale

==================================================
17. ERROR HANDLING & ROBUSTNESS
===============================

Analyze:

* Resource loading failures
* Invalid entities
* Missing textures/fonts/sounds
* Invalid paths
* Empty containers
* Out-of-range access
* Null pointers
* Invalid game states
* Failed pathfinding
* Invalid attack targets

Determine whether failure behavior is explicit and safe.

==================================================
18. TESTABILITY
===============

Analyze how testable the architecture is.

Identify systems that are:

* easy to unit test
* difficult to unit test
* tightly coupled to SFML
* tightly coupled to global state
* dependent on the actual game window
* dependent on timing/frame state

Determine whether game logic can be tested independently from rendering.

==================================================
19. ARCHITECTURAL SMELLS
========================

Create a dedicated list of architectural smells.

Examples:

* God Object
* God Manager
* Singleton
* Service Locator
* Feature Envy
* Shotgun Surgery
* Tight Coupling
* Circular Dependency
* Primitive Obsession
* Data Clumps
* Long Method
* Large Class
* Divergent Change
* Inappropriate Intimacy
* Hidden Dependency
* Anemic Domain Model

Only report smells that are actually supported by the code.

==================================================
20. PRIORITIZED FINDINGS
========================

Create a final prioritized table:

Severity:
CRITICAL
HIGH
MEDIUM
LOW

Columns:

Issue
Location
Category
Why it is a problem
Evidence from code
Impact
Recommended architectural direction

Do NOT implement any recommendation.

Then provide:

### Top 10 issues

Rank the ten most important architectural/code-quality problems.

For each explain:

* Why it matters
* What future problem it creates
* What should conceptually change

==================================================
21. FINAL ARCHITECTURE ASSESSMENT
=================================

Give the project an engineering assessment in these categories:

OOP Design
SOLID
Clean Code
C++17 Quality
Memory Safety
Resource Management
Rendering Architecture
Collision Architecture
Pathfinding Architecture
Attack/Interaction Architecture
Game Loop
Coupling
Cohesion
Testability
Performance
Extensibility

Use a 1–10 score for each category.

For every score provide concrete evidence.

Finally answer:

1. What is the strongest part of the architecture?
2. What is the weakest part?
3. What is the biggest architectural risk?
4. What would you refactor first?
5. What should NOT be refactored yet?
6. What design decisions are currently good?
7. What will likely become problematic as the game grows?
8. Is the current architecture appropriate for a small/medium game?
9. What architectural evolution would you recommend over the next 3 development stages?

IMPORTANT FINAL RULE:

This is an AUDIT, not an implementation task.

Do not change the repository.

Do not create files.

Do not "fix" anything.

First understand the system, then critique it.

Every significant criticism must be grounded in the actual implementation. 

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 25.4s)

**Tool: bash**




**Tool: bash**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.9s)

**Tool: bash**





**Tool: bash**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 9.7s)

**Tool: read**






**Tool: read**

**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 30.9s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 11.4s)

**Tool: read**






**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 65.2s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 8.2s)

**Tool: glob**




**Tool: glob**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 6.8s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 12.1s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 8.3s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 6.9s)

**Tool: read**






**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.0s)

**Tool: read**





**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.2s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 9.6s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 10.4s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 14.4s)

**Tool: read**





**Tool: read**

**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 12.4s)

**Tool: read**





**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 15.3s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 9.5s)

**Tool: read**





**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 8.3s)

**Tool: read**





**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 8.8s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.8s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 8.3s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 7.6s)

**Tool: read**





**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 11.2s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 20.8s)

**Tool: read**




**Tool: read**

---

## Assistant (Build · Nemotron 3 Ultra 550B A55B · 311.6s)

Now I have a thorough understanding of the codebase. Let me compile the comprehensive audit.

---

# COMPREHENSIVE CODEBASE AUDIT: SFML3

## 1. REPOSITORY & ARCHITECTURE DISCOVERY

### Directory Structure & Build System
- **Visual Studio 2022** (`v143`) with `.sln`/`.vcxproj` (not CMake)
- **SFML 3.1** at hardcoded `C:\SFML-3.1.0\SFML-3.1.0` (DLLs checked into repo)
- **Source tree** under `src/` with 13 subsystem folders
- **Assets**: `Assets/map.ldtk` (LDtk 1.5.x JSON), fonts, textures
- **Entry point**: `main.cpp` → `Application::GameApplication` → `GameManager`

### Major Subsystems (13 folders)
| Subsystem | Purpose |
|-----------|---------|
| `Application` | Window loop, scenes, SFML event routing, camera |
| `Bootstrap` | Translates authored DTOs → world, collision, entity profiles, render scene |
| `Core` | `GameManager` facade connecting session, snapshots, world UI, renderer |
| `Entity` | Components (`BaseEntity` + 22 component types), `EntityFactory`, assembly profiles |
| `Gameplay` | `GameSession`, `SimulationPipeline`, 13 systems, intents/events, catalogs |
| `Input` | `SfmlInputAdapter` converts SFML events → `InputSnapshot` |
| `Map` | `LdtkProjectLoader`/`LdtkWorldLoader` parses LDtk → `AuthoredWorldDto` |
| `Navigation` | A* pathfinding (`Grid`, `RoutePlanner`, `System`), ramp portals |
| `Physics` | `CollisionWorld`, ramp traversal, entity movement resolver |
| `Presentation` | `WorldSnapshotBuilder`, `VisualFeedbackSystem`, immutable snapshots |
| `Rendering` | `WorldRenderer`, `RenderSceneBuilder`, `RenderCommandExecutor`, ramp occlusion |
| `UI` | Screen UI (main menu, HUD) + World UI (selection, pawn tools, building menus) |
| `World` | `GameWorld` (map, terrain, nav grid, entity registry), `EntityRegistry` |

### Architecture Style
- **Component-oriented** (not full ECS): `EntityRegistry` owns `BaseEntity` aggregates; systems own behavior
- **Intent/Event architecture**: `InputSnapshot` → `IntentBuffer` → `SimulationPipeline` → `GameplayEventBuffer` → `VisualFeedbackSystem`
- **Immutable presentation boundary**: `WorldSnapshotBuilder` creates read-only snapshots for rendering/UI
- **LDtk authoring path**: LDtk JSON → `AuthoredWorldDto` → `WorldBootstrap` → `GameWorld` + `RenderScene`

---

## 2. CLASS-BY-CLASS OOP AUDIT

### Core Classes Analysis

| Class | Responsibility | SRP Violation? | Coupling Issues | Notes |
|-------|---------------|----------------|-----------------|-------|
| **`GameApplication`** | Window loop, event routing, scene sync, camera | **YES** - mixes app lifecycle, UI, input, rendering, game coordination | High: owns `GameManager`, `ScreenUi`, `SfmlInputAdapter`, `WorldCamera`, `RenderWindow` | God Object candidate (230 lines) |
| **`GameManager`** | Loading facade, session update/render, world pointer handling, snapshot rebuild | **YES** - mixes initialization, input translation, snapshot building, UI event handling | High: 11 direct dependencies across Gameplay, Presentation, Rendering, UI, World | 305 lines; "facade" doing too much |
| **`GameSession`** | Owns simulation session, control assignments, simulation pipeline, selection, building placement | **MILD** - cohesive session ownership but bundles many sub-states | Moderate: owns 7 sub-objects directly | 111 lines; reasonable for session owner |
| **`SimulationPipeline`** | Authoritative frame order (24 systems in sequence) | **NO** - single responsibility: frame ordering | Low: depends on systems via composition | 94 lines; excellent separation |
| **`GameWorld`** | Map, terrain collision, nav grid, entity profiles, entity registry, spawning | **YES** - mixes map runtime, collision, nav, entity management | Moderate: owns `EntityRegistry`, `Navigation::Grid`, `TerrainCollisionMap` | 122 lines; could split |
| **`EntityRegistry`** | Sole runtime entity owner; `EntityId`-based lookup | **NO** - single responsibility | Low: only `BaseEntity`, `EntityId` | 94 lines; clean |
| **`BaseEntity`** | Transitional component storage (22 optional components) | **YES** - "God Component" holding ALL possible components | High: 22 component types, every system touches it | 103 lines; anemic domain model |
| **`EntityFactory`** | Instantiates components from spawn/profile | **NO** - single responsibility | Low: `BaseEntity`, `EntityAssemblyProfile`, `EntitySpawn` | 114 lines; good factory |
| **`WorldBootstrap`** | Composes `AuthoredWorldDto` → `GameWorld` + `RenderScene` | **NO** - single responsibility | Moderate: coordinates 4 builders | 58 lines; good composition root |
| **`EntityAssemblyCatalog`** | Combines catalogs into component recipes (26 entity kinds) | **NO** - single responsibility | Moderate: pulls from 6 catalogs | 140 lines; good bootstrap composition |
| **`CollisionWorld`** | Authoritative geometry queries/projection over immutable + runtime bodies | **NO** - single responsibility | Moderate: `RampTraversalSystem`, `TerrainCollisionPolicy`, `EntityCollisionPolicy` | 246 lines; complex but focused |
| **`Navigation::System`** | Budgeted A*, ramp portals, route stages, dynamic obstacles | **YES** - mixes path planning, ramp traversal state, movement direction | High: `CollisionWorld`, `Grid`, `RoutePlanner`, `NavigationAgentComponent` | 632 lines; **largest class** |
| **`WorldRenderer`** | Draws render snapshot via `RenderQueueBuilder`, ramp stencil, command executor | **NO** - single responsibility | Low: `RenderScene`, `WorldTextureStore`, `RampStencilPass` | 43 lines; clean |
| **`RenderSceneBuilder`** | Translates authored LDtk → render prototypes (tiles, entities, ramps, foam) | **YES** - mixes tile parsing, entity visual building, animation assets, ramp groups | High: LDtk JSON, `EntityAnimationCatalog`, `ResourceVisualCatalog` | 833 lines; **2nd largest** |

### Inheritance & Polymorphism
- **Minimal inheritance**: `BaseEntity` has virtual destructor only; no polymorphic entity types
- **No interfaces**: Systems are concrete classes with value semantics
- **Composition over inheritance**: Consistently used (e.g., `SimulationPipeline` owns systems)

### Ownership & Lifetime
- **Clear ownership**: `EntityRegistry` owns `unique_ptr<BaseEntity>`; `GameWorld` owns `EntityRegistry`
- **EntityId references**: Cross-system references use stable `EntityId` (not raw pointers)
- **Frame-owned buffers**: `IntentBuffer`, `GameplayEventBuffer` cleared each frame
- **No shared_ptr**: Unique ownership throughout; no circular refs

---

## 3. SOLID ANALYSIS

### S — Single Responsibility Principle

| Class | Violations | Severity |
|-------|------------|----------|
| **`GameApplication`** | Window management, event routing, UI handling, camera, game coordination, input, rendering loop | **HIGH** |
| **`GameManager`** | Runtime initialization, input translation, session update, snapshot rebuild, world UI interaction, debug toggle, resource model | **HIGH** |
| **`BaseEntity`** | 22 component accessors; every system reaches into it | **HIGH** (anemic domain) |
| **`Navigation::System`** | Path planning, ramp traversal state machine, movement direction calc, retry logic, route following | **HIGH** |
| **`RenderSceneBuilder`** | Tile parsing, entity visual building, animation asset resolution, ramp tile grouping, foam generation | **HIGH** |
| **`PawnWorkSystem`** | Target acquisition, route planning, worker FSM, idle handling, acquisition scheduling, facing | **MEDIUM** |

**Why it matters**: `GameApplication` and `GameManager` are central bottlenecks; any change to input, rendering, UI, or gameplay risks touching them. `BaseEntity` forces every system to know about all components.

### O — Open/Closed Principle

| Extension Point | Current State | Issue |
|-----------------|---------------|-------|
| **New entity kind** | Requires: `EntityKind` enum, `EntityAssemblyCatalog` entry, `EntityAssemblyProfile`, `EntityFactory` support, rendering catalog, collision profile, UI profile | **Shotgun Surgery** - 8+ files |
| **New attack type** | `AttackComponent` + `AttackProfile` + `ActionSystem` + `AttackResolver` + `CombatProfileCatalog` | Modifies `ActionSystem.apply()` directly |
| **New resource type** | `ResourceKind` enum, `ResourceProfileCatalog`, `ResourceSourceComponent`, `ResourceHarvestSystem`, `LootProfileCatalog`, rendering | Scattered across 6+ catalogs |
| **New pawn job** | `PawnJob` enum, `ResourceWorkStrategy`, `PawnWorkSystem` logic, `EntityUiProfile` | Strategy pattern helps but system logic hardcoded |
| **New building type** | `BuildingArchetype`, `BuildingComponentDefinition`, `BuildingPlacementSystem`, `BuildingPlacementValidator`, UI | Scattered |

**Rating**: **POOR** - Adding features requires modifying multiple existing classes rather than extending cleanly.

### L — Liskov Substitution Principle

- **No inheritance hierarchies to violate LSP** (no polymorphic entity types, no abstract base classes for systems)
- **Virtual only on `BaseEntity` destructor** - correct
- **Composition used correctly** - no incorrect "is-a" relationships

### I — Interface Segregation Principle

| Overly Large Interface | Problem |
|------------------------|---------|
| **`BaseEntity`** (103 lines, 46 accessors) | Every system depends on all components; no capability-based interfaces |
| **`GameManager`** (40 methods) | `GameApplication` calls 15+ methods; UI calls 6+; debug touches internals |
| **`CollisionWorld`** (15 public methods) | Navigation, Movement, Harvest, Building all depend on different subsets |
| **`Navigation::System`** (15 public methods) | `PawnWorkSystem`, `MovementSystem`, `RoutePlanner` all use different methods |

**Rating**: **POOR** - `BaseEntity` is the worst offender; systems must include full header and access components they don't own.

### D — Dependency Inversion Principle

```
HIGH-LEVEL (Gameplay)                          LOW-LEVEL (Implementation)
┌─────────────────────────────────────────────────────────────────────┐
│ GameSession → SimulationPipeline → Systems                          │
│     │                                        │                      │
│     ▼                                        ▼                      │
│ IntentBuffer                          CollisionWorld (concrete)     │
│ GameplayEventBuffer                   Navigation::System (concrete) │
│ SelectionState                        RenderScene (concrete)        │
│ ResourceStockpile                     WorldRenderer (concrete)      │
└─────────────────────────────────────────────────────────────────────┘
```

**Violations**:
1. **Gameplay depends on concrete `CollisionWorld`** - `MovementSystem`, `PawnWorkSystem`, `ResourceHarvestSystem`, `ActionSystem` all take `CollisionWorld&`
2. **Gameplay depends on concrete `Navigation::System`** - `PawnWorkSystem` calls `plan()`, `cancel()`, `movementDirection()`
3. **`GameManager` depends on concrete `WorldRenderer`, `WorldDebugRenderer`, `WorldUiRenderer`** - not interfaces
4. **`RenderSceneBuilder` parses LDtk JSON directly** - couples rendering to authoring format
5. **`SfmlInputAdapter` is the ONLY input class** - gameplay `InputSnapshot` shaped by SFML

**Rating**: **POOR** - High-level gameplay logic directly coupled to low-level physics/navigation/rendering implementations.

---

## 4. OOP DESIGN QUALITY

### Encapsulation
- **Good**: `EntityRegistry` hides `vector<Record>`; `EntityId` is opaque handle
- **Poor**: `BaseEntity` exposes 46 getters; `CollisionWorld` exposes `bodies()` vector
- **Anemic Domain**: `BaseEntity` is pure data; all behavior in external systems

### Abstraction
- **Good**: `Intent`/`Event` types are well-defined semantic boundaries
- **Good**: `SimulationFrameInput` / `SimulationSessionState` separate read/write
- **Missing**: No abstraction for collision queries (concrete `CollisionWorld` everywhere)

### Polymorphism
- **Minimal**: Only `BaseEntity` virtual destructor
- **Strategy pattern used**: `ResourceWorkStrategy` for pawn jobs (good)
- **Missing**: No polymorphic attack types, resource types, entity behaviors

### Composition vs Inheritance
- **Strong composition**: `GameSession` owns 7 sub-objects; `SimulationPipeline` owns 3 systems
- **No inheritance misuse**: Correctly avoids entity inheritance hierarchy

### Information Hiding
- **Good**: `EntityRegistry` internal vector hidden; `EntityId` opaque
- **Poor**: `CollisionWorld::bodies()` returns mutable reference to internal vector
- **Poor**: `BaseEntity` exposes all components publicly

### Mutable State
- **Frame-clear buffers**: `IntentBuffer`, `GameplayEventBuffer` - good pattern
- **System-owned state**: `NavigationAgentComponent` holds path state (appropriate)
- **Session state**: `GameSession` owns `SelectionState`, `BuildingPlacementState` - appropriate

### God Objects
1. **`GameApplication`** (230 lines) - App + Window + Input + UI + Camera + Game coordination
2. **`GameManager`** (305 lines) - Initialization + Session + Snapshot + UI + Debug + Resources
3. **`BaseEntity`** (103 lines, 46 methods) - Universal component bag
4. **`Navigation::System`** (632 lines) - Pathfinding + Ramp traversal + Movement + Retry logic
5. **`RenderSceneBuilder`** (833 lines) - LDtk parsing + Tile building + Entity visuals + Animations + Ramps

### Manager/Controller Classes
- **`GameManager`** - facade doing too much (not pure coordination)
- **`EntityRegistry`** - correctly named, single responsibility
- **`SimulationPipeline`** - correctly named, single responsibility (frame order)

---

## 5. COUPLING & COHESION

### Dependency Graph (Conceptual)

```
SFML Window/Events
       │
       ▼
┌──────────────────┐
│  GameApplication │ ◄──────────┐
└────────┬─────────┘            │
         │ owns                 │
         ▼                      │
┌──────────────────┐            │
│    GameManager   │            │
└────┬────┬────┬────┘            │
     │    │    │                 │
     ▼    ▼    ▼                 │
┌──────┐ ┌──────────┐ ┌─────────┐ │
│Session│ │Renderer  │ │ScreenUI │ │
└──┬───┘ └──────────┘ └────┬────┘ │
   │                       │      │
   ▼                       ▼      │
┌──────────────┐    ┌───────────┐  │
│Simulation    │    │WorldUI    │  │
│Pipeline      │    │Interaction│  │
└──────┬───────┘    └─────┬─────┘  │
       │                  │        │
       ▼                  ▼        │
┌──────────────┐    ┌───────────┐  │
│GameWorld     │    │WorldUi    │  │
│(Entities,   │    │ViewModel  │  │
│ Nav, Coll)  │    └───────────┘  │
└──────┬───────┘                  │
       │                          │
       ▼                          │
┌──────────────┐                  │
│EntityRegistry│◄─────────────────┘
└──────────────┘
```

### High Coupling Clusters

| Cluster | Classes | Coupling Type |
|---------|---------|---------------|
| **Gameplay Core** | `GameSession`, `SimulationPipeline`, `GameWorld`, `EntityRegistry`, `CollisionWorld`, `Navigation::System` | Tight - concrete deps |
| **Presentation** | `GameManager`, `WorldSnapshotBuilder`, `WorldRenderer`, `VisualFeedbackSystem` | Tight - snapshot format |
| **Bootstrap** | `WorldBootstrap`, `EntityAssemblyCatalog`, `RenderSceneBuilder`, `TerrainCollisionBuilder` | One-time init; acceptable |
| **UI ↔ Gameplay** | `GameManager`, `WorldUiInteraction`, `ScreenUi`, `GameSession` | One-way (UI→Intent) - good |

### Circular Dependencies
- **None detected** - dependency direction is consistently:
  `Input → Gameplay → World/Physics/Navigation → Presentation/Rendering/UI`

### High Fan-In (Many Depend On)
1. **`BaseEntity`** - Every gameplay system, `CollisionBodyAdapter`, `WorldSnapshotBuilder`
2. **`EntityRegistry`** - `GameWorld`, `GameSession`, all systems, `CollisionBodyAdapter`
3. **`CollisionWorld`** - `MovementSystem`, `PawnWorkSystem`, `ResourceHarvestSystem`, `ActionSystem`, `Navigation::System`, `EntityMovementResolver`
4. **`Navigation::System`** - `PawnWorkSystem`, `SimulationPipeline`, `AiIntentSystem`
5. **`GameManager`** - `GameApplication`, `GameSession`, `WorldSnapshotBuilder`, UI, Renderer

### High Fan-Out (Depends On Many)
1. **`GameApplication`** - 8 direct dependencies
2. **`GameManager`** - 11 direct dependencies
3. **`RenderSceneBuilder`** - 10+ catalogs + LDtk JSON
4. **`EntityAssemblyCatalog`** - 6 gameplay/physics catalogs
5. **`PawnWorkSystem`** - 7 parameters in `collect()`

### Low Cohesion Classes
- **`PawnWorkSystem::collect()`** (532 lines) - Does target acquisition, route planning, FSM, idle handling, facing, acquisition scheduling
- **`Navigation::System::plan()`** (270+ lines) - Route stages, ramp logic, local planning, retry, detour logic all in one method
- **`RenderSceneBuilder::build()`** (260+ lines) - Tiles, entities, ramps, foam, prototypes, runtime visuals

---

## 6. RESOURCE SYSTEM AUDIT

### Texture/Font/Sound Ownership
- **`WorldTextureStore`** (in Rendering): Owns `sf::Texture` via `unique_ptr`, loads from `RenderScene` tilesets
- **`UiAssets`** (in UI): Owns cursor textures, sprite textures, font (`arial.ttf` from root)
- **No Sound system found** - SFML audio DLLs present but no usage in code

### Loading & Caching
- **Textures**: Loaded once at `WorldRenderer::initialize()` via `RenderScene.tilesets`
- **Fonts**: Loaded at `ScreenUi::initialize()` - single `arial.ttf`
- **Animations**: `AsepriteAnimationValidation` validates at startup; metadata in `AnimationSampling`

### Resource Lifetime
- **Textures**: Live for `WorldRenderer` lifetime (game session)
- **Fonts**: Live for `ScreenUi` lifetime (application)
- **No unloading**: Resources never released until process exit
- **No hot-reload**: Not supported

### Issues Found

| Issue | Location | Severity |
|-------|----------|----------|
| **Hardcoded SFML path** | `validate.bat`, `.vcxproj` points to `C:\SFML-3.1.0` | **MEDIUM** - Not portable |
| **Font in repo root** | `arial.ttf` at repo root (915KB) | **LOW** - Should be in Assets/ |
| **DLLs checked in** | 6 SFML DLLs (20MB) in repo root | **LOW** - Binary bloat |
| **No resource manager abstraction** | `WorldTextureStore`, `UiAssets` separate | **LOW** - Acceptable for current scale |
| **No missing-resource fallback** | `loadRequiredTextures()` returns `bool` but callers don't handle gracefully | **MEDIUM** - Crashes on missing asset |
| **`UiAssets` loads cursors/sprites individually** | No atlas/batching | **LOW** - Minor perf |

### Global State
- **No global resource singleton** - Good
- **`WorldTextureStore` owned by `WorldRenderer`** - Good
- **`UiAssets` owned by `ScreenUi`** - Good

---

## 7. RENDERING SYSTEM AUDIT

### Ownership & Responsibility
| Component | Owns | Responsibility |
|-----------|------|----------------|
| `GameApplication` | `sf::RenderWindow` | Window creation, view setup |
| `GameManager` | `WorldRenderer`, `WorldDebugRenderer`, `WorldUiRenderer` | Render coordination |
| `WorldRenderer` | `WorldTextureStore`, `RampStencilPass`, `RenderCommandExecutor` | World drawing |
| `RenderSceneBuilder` | `RenderScene` (tiles, entities, ramps, prototypes) | Static render data prep |

### Render Flow
```
GameApplication::render()
  → m_window.clear()
  → m_window.setView(m_camera.view())
  → m_game.render()  // GameManager::render()
       → m_renderer.draw(target, m_snapshot.render, presentationTime)
            → RenderQueueBuilder::build(scene, snapshot)
            → RampStencilPass::prepare(target, queue)
            → RenderCommandExecutor::draw(target, queue, textures, rampMaskBits, animationTime)
  → m_window.setView(m_screenUi.view())
  → m_screenUi.draw(m_window)
  → m_window.display()
```

### Camera/View Handling
- **`WorldCamera`**: Smooth follow with `snapTo()` and `fitToWindow()`; 1920x1080 window
- **`ScreenUi`**: Fixed 1280x720 logical view with letterboxing

### Sprite/Texture Management
- **`RenderScene`**: Immutable prototypes (tiles, entities, ramps, resource visuals)
- **`RenderSnapshot`**: Frame data (entity positions, animation state, opacity)
- **`RenderQueueBuilder`**: Converts snapshot + scene → `RenderQueue` (sorted commands)
- **`RenderCommandExecutor`**: Executes draw calls with texture binding

### Animation
- **`AnimationPlayback`**: Samples from `AnimationVisual` (validated Aseprite metadata)
- **`AnimationSampling`**: Frame selection from uniform/per-frame durations
- **No hardcoded frame rates** - Uses authored frame durations

### Ramp Rendering (Complex)
- **`RampStencilPass`**: Creates stencil masks for ramp occlusion
- **`RampOcclusionComposer`**: Pentagonal occlusion regions, `OnRampP1` overlay tiles
- **Level ordering**: Tiles grouped by level; ramps split upper/lower render planes

### Coupling Analysis
| Coupling | Assessment |
|----------|------------|
| **Gameplay → Rendering** | **NONE** - Gameplay knows nothing of SFML/rendering |
| **Rendering → Gameplay** | **ONE-WAY** - `WorldSnapshotBuilder` reads `GameWorld`/`EntityRegistry` |
| **UI → Rendering** | **ONE-WAY** - `ScreenUi` draws to `RenderTarget` |
| **SFML in Gameplay** | **ZERO** - Clean separation |

### Issues
| Issue | Location | Severity |
|-------|----------|----------|
| **`RenderSceneBuilder` parses LDtk JSON** | 833 lines of JSON parsing mixed with render logic | **HIGH** - Violates separation; rendering shouldn't parse authoring format |
| **`WorldTextureStore` loads textures synchronously** | Blocking I/O at startup | **LOW** - Acceptable for current scale |
| **No render abstraction** | `WorldRenderer` concrete, used directly by `GameManager` | **MEDIUM** - Hard to test/swap |
| **Ramp rendering complexity** | `RampStencilPass`, `RampOcclusionComposer`, pentagonal masks | **HIGH** - Fragile; hard to verify |

---

## 8. COLLISION SYSTEM AUDIT

### Participants
- **Static**: Terrain (per-level `TileMaskCollider`), Ramps (`RampTraversalGeometry`)
- **Dynamic**: Entities with `CollisionComponent` (ellipse or tile mask)

### Data Location
- **Terrain**: `TerrainCollisionMap` (owned by `GameWorld`) → `TerrainCollisionPolicy`
- **Ramps**: `RampTraversalGeometry` vector (owned by `CollisionWorld`)
- **Entities**: `CollisionBodyView` (adapted from `BaseEntity` each frame)

### Detection & Resolution
```
CollisionWorld::projectPosition(CollisionQuery)
  → RampTraversalSystem: ramp entry/exit, side push, ground barriers
  → TerrainCollisionPolicy: push out at level
  → EntityCollisionPolicy: push out at level (dynamic entities)
  → Returns CollisionProjection {position, rampState, corrected, valid}
```

### Ownership
- **`CollisionWorld`**: Owns `m_bodies` (vector of `CollisionBodyView`), rebuilds index on removal
- **`CollisionBodyAdapter::fromRegistry()`**: Creates views from `EntityRegistry` each frame
- **`EntityMovementResolver`**: Uses `CollisionWorld` for stepped movement + projection

### Coupling
| System | Coupling |
|--------|----------|
| `MovementSystem` | Calls `EntityMovementResolver` → `CollisionWorld::projectPosition()` |
| `PawnWorkSystem` | Calls `CollisionWorld::allowsPosition()`, `collisionLevel()` |
| `ResourceHarvestSystem` | Calls `CollisionWorld::allowsPosition()` via `attackRangeOverlaps()` |
| `ActionSystem` | Updates `CollisionWorld` after level override |
| `BuildingPlacementSystem` | Queries `CollisionWorld` for validity |
| `Navigation::System` | Uses `CollisionWorld` for dynamic obstacle masks |

### Issues

| Issue | Location | Severity |
|-------|----------|----------|
| **Ramp logic split across 3 systems** | `RampTraversalSystem`, `RampCollisionPolicy`, `Navigation::System` | **HIGH** - Fragile; ramp behavior scattered |
| **`CollisionWorld::bodies()` returns mutable ref** | Allows external mutation of internal state | **MEDIUM** - Breaks encapsulation |
| **Dynamic obstacle mask rebuilt per search** | `RoutePlanner` creates mask from `CollisionWorld.bodies()` | **MEDIUM** - Acceptable; budgeted |
| **`projectPosition()` does 4 iterations max** | Hardcoded `maximumProjectionIterations = 4` | **LOW** - Tunable constant |
| **No broad-phase** | O(N) entity checks in `EntityCollisionPolicy` | **LOW** - N is small (~50 entities) |
| **Coordinate system assumptions** | World pixels; ramp geometry in world space | **LOW** - Consistent |

---

## 9. PATHFINDING SYSTEM AUDIT

### Algorithm & Representation
- **Algorithm**: A* on uniform 8px grid (`Navigation::cellSize = 8`)
- **Graph**: `Navigation::Grid` (immutable per-level `LevelGrid` + ramp portals)
- **Static walkability**: Cached in `NavigationSurface` per level + agent footprint
- **Dynamic obstacles**: Layered per search via `CollisionWorld` bodies → bitmask

### Key Classes
| Class | Responsibility |
|-------|----------------|
| `AStarPathfinder` | Pure resumable A*; sees `LevelGrid` + traversability callbacks |
| `NavigationSurface` | Cached static walkability (terrain + ramp exclusions) |
| `RoutePlanner` | Budgeted jobs, dynamic masks, job reuse, route conversion |
| `Navigation::System` | High-level: route stages, ramp portals, retry logic, movement direction |
| `NavigationAgentComponent` | Per-agent path state (waypoints, route stage, rejected ramps) |

### Flow
```
PawnWorkSystem::collect()
  → Navigation::System::plan(grid, collisionWorld, agentBody, request, agent, dt)
       → RoutePlanner::request() → AStarPathfinder (budgeted nodes)
       → Converts RoutePlan → NavigationAgentComponent waypoints
  → Navigation::System::movementDirection() → MoveIntent
```

### Performance Safeguards
- **Global node budget**: `m_pathfindingNodesPerFrame = 256` (tunable)
- **Per-search quantum**: `RoutePlanner` advances jobs incrementally
- **Round-robin pending searches**: `RoutePlanner` processes fairly
- **Staggered acquisition**: `PawnWorkSystem` processes 1 new target/frame
- **Retry delays**: `failedPathRetryDelay = 0.25f`, `rejectedRampRetryDelay = 3.0f`
- **Job reuse**: `RoutePlanner` reuses buffers; `NavigationAgentComponent` retains route

### Coupling
- **Gameplay → Pathfinding**: `PawnWorkSystem` calls `Navigation::System::plan()`, `cancel()`, `movementDirection()`
- **Pathfinding → Physics**: `RoutePlanner` uses `CollisionWorld` for dynamic masks
- **Pathfinding → World**: `Navigation::Grid` built from `TerrainCollisionMap` + ramps

### Issues

| Issue | Location | Severity |
|-------|----------|----------|
| **`Navigation::System` is 632 lines** | Monolithic; mixes high-level policy with low-level A* | **HIGH** - Should split |
| **Ramp traversal logic duplicated** | `Navigation::System` + `RampTraversalSystem` + `RampCollisionPolicy` | **HIGH** - Inconsistent risk |
| **No interface for pathfinding** | Gameplay depends on concrete `Navigation::System` | **MEDIUM** |
| **`RoutePlanner` rebuilds dynamic mask per request** | Iterates all `CollisionWorld.bodies()` | **LOW** - Budgeted |
| **Hardcoded 8px grid** | `Navigation::cellSize = 8`; not configurable | **LOW** - Authored for this scale |

---

## 10. ATTACK SYSTEM AUDIT

### Flow
```
Input (Space) 
  → SfmlInputAdapter::handleEvent() 
  → InputSnapshot{primaryAttackPressed=true}
  → PlayerIntentSystem::collect() 
  → AttackIntent{actor, direction}
  → SimulationPipeline → ActionSystem::startAttacks()
       → ActionSystem::apply(AttackIntent)
            → actor->action().startAttack(duration, facing, direction)
            → AttackResolver::resolve(actorId, actor)
                 → For each target at same collision level with matching kind:
                      → interactionAreaIntersectsAttack(targetArea, attackEllipse)
                      → attackSeparation() → KnockbackComponent
```

### Components
- **`AttackComponent`**: Holds `AttackProfile` (damage, duration, effect, area)
- **`ActionComponent`**: Tracks `ActionState::Attacking`, elapsed time, facing
- **`AttackProfile`**: `area` (ellipse radii, sweep degrees, local center), `target` (entity kind), `effect` (knockback), `duration`

### Range Representation
- **Authored**: LDtk `Attack_Range` tileset tags → `EntitySpawn.attackRangeCells`
- **Runtime**: `BaseEntity.attackRange()` = `InteractionArea` (oriented cells)
- **Attack area**: `AttackProfile.area` = ellipse + sweep sector (authored in catalog)

### Target Detection
- **`AttackResolver::resolve()`**: Iterates ALL entities in registry (O(N))
- **Filters**: Same collision level, matching `attack.target.entityKind`, has `interaction()`
- **Test**: `interactionAreaIntersectsAttack()` - samples 10 points per interaction cell

### Issues

| Issue | Location | Severity |
|-------|----------|----------|
| **O(N) target scan** | `AttackResolver::resolve()` loops all entities | **MEDIUM** - N small now; will scale poorly |
| **Attack logic in 3 places** | `ActionSystem` (start), `AttackResolver` (resolve), `AttackComponent` (data) | **MEDIUM** - Scattered |
| **Only knockback effect** | `AttackEffectKind::Knockback` only; no damage, status, projectile | **HIGH** - Not extensible |
| **Single target kind per attack** | `attack.target.entityKind` = single `EntityKind` | **HIGH** - Can't attack multiple types |
| **No cooldown system** | `ActionComponent` tracks state but no cooldown between attacks | **MEDIUM** |
| **Animation not authoritative** | Gameplay timing mirrors animation but emits hit itself | **LOW** - By design |
| **Direction from input movement** | `AttackIntent.direction = input.primaryMovement` | **MEDIUM** - Can't aim independently |

### Extensibility Gaps for Future
- **Melee vs Ranged**: No projectile component; all instant
- **Abilities**: No ability system; only basic attack
- **Damage types**: Single `damagePerHit` float
- **Status effects**: Only knockback via `KnockbackComponent`
- **Multiple enemies**: `attack.target.entityKind` = single kind

---

## 11. INTERACTION SYSTEM AUDIT

### Flow
```
Player clicks (WorldUiInteraction)
  → WorldUiInteraction::pointerReleased() → WorldUiAction{SelectEntity/AssignPawnJob/ChooseBuilding}
  → GameManager::enqueueWorldUiAction() → GameSession::enqueue(Intent)
  → SimulationPipeline → SelectionSystem / PawnJobSystem / BuildingPlacementSystem
```

### Interaction Range
- **Authored**: LDtk `Interaction_Range` tileset tags → `EntitySpawn.interactionCells`
- **Runtime**: `BaseEntity.interaction()` = `InteractionArea` (oriented cells)
- **Pawn approach**: `ResourceTargetQueries::approachSlots()` computes valid approach cells where attack range overlaps interaction area

### Pawn Job Interaction
```
PawnWorkSystem::collect()
  → ResourceTargetQueries::approachSlots(pawn, target, grid, slots)
  → Navigation::System::plan() with goalCells = slots
  → WorkerPhase::Interacting when attackRangeOverlaps()
  → ResourceHitIntent → ResourceHarvestSystem::apply()
```

### Issues

| Issue | Location | Severity |
|-------|----------|----------|
| **UI interaction hardcoded** | `WorldUiInteraction` knows `PawnJob`, `BuildingArchetype`, `EntityUiProfile` | **MEDIUM** - UI coupled to gameplay enums |
| **Selection only for pawns** | `SelectionSystem` only selects entities with `PawnComponent` | **LOW** - By design |
| **Interaction range = attack range for pawns** | `approachSlots` uses attack range overlap | **LOW** - Intentional |
| **No generic interactable interface** | Only `ResourceSourceComponent` and `BuildingComponent` have interaction | **MEDIUM** - Hard to add new interactables |
| **World UI hits `WorldUiViewModel` not entities** | Good separation | **GOOD** |

---

## 12. GAME LOOP & SOFTWARE FLOW

### Initialization Sequence
```
main()
  → validateAsepriteAnimationAssets()
  → GameApplication(mapPath)
       → GameApplication::initialize()
            → GameManager::initialize(mapPath)
                 → LdtkProjectLoader::loadFromFile()
                 → LdtkWorldLoader::build() → AuthoredWorldDto
                 → WorldBootstrap::build() → GameWorld + RenderScene
                 → GameSession::initialize(GameWorld)
                 → WorldRenderer::initialize(RenderScene)
                 → WorldUiRenderer::initialize()
            → WorldCamera setup
            → ScreenUi::initialize(window)
  → GameApplication::run()
```

### Main Loop (GameApplication::run)
```cpp
while (m_window.isOpen()) {
    processEvents();           // SFML events → InputSnapshot, UI actions
    dt = min(clock.restart(), 0.05f);
    update(dt);                // GameManager::update() → GameSession::update()
    render();                  // GameManager::render() → WorldRenderer + ScreenUi
}
```

### Update Sequence (GameManager::update → GameSession::update → SimulationPipeline::update)
```
1. PlayerIntentSystem::collect()      // Input → MoveIntent, AttackIntent, BuildIntent, LevelOverrideIntent
2. AiIntentSystem::collect()          // Authored routes → MoveIntent
3. SelectionSystem::apply()           // SelectEntityIntent → SelectionState
4. PawnJobSystem::apply()             // AssignPawnJobIntent → PawnComponent.job
5. BuildingPlacementSystem::apply()   // Building intents → BuildingPlacementState
6. CollisionWorld built               // From EntityRegistry (new buildings included)
7. Navigation::System::beginFrame()   // Update dynamic obstacle masks
8. PawnWorkSystem::collect()          // Worker FSM → MoveIntent, ResourceHitIntent
9. ResourceHarvestSystem::apply()     // ResourceHitIntent → damage, drops, events
10. ActionSystem::applyLevelOverrides() // LevelOverrideIntent → entity level change
11. ActionSystem::startAttacks()      // AttackIntent → ActionComponent + AttackResolver
12. BuildingSystem::completeNearby()  // BuildIntent → BuildingComponent progress
13. MovementSystem::apply()           // MoveIntent → EntityMovementResolver → CollisionWorld
14. ExternalMotionSystem::update()    // Authored route followers
15. PickupSystem::collectContacts()   // Collector + Pickup overlap → stockpile
16. EntityStateSystem::update()       // Animation, action, knockback timers
```

### Post-Simulation (GameManager::update)
```
17. VisualFeedbackSystem::consume(events)  // Hit squash, tint, shake
18. VisualFeedbackSystem::update(dt)
19. WorldSnapshotBuilder::build()          // Immutable snapshot for render/UI
20. VisualFeedbackSystem::apply(snapshot)
```

### Issues
| Issue | Location | Severity |
|-------|----------|----------|
| **Fixed 0.05f dt clamp** | `GameApplication::run()` | **LOW** - Prevents spiral of death |
| **CollisionWorld rebuilt every frame** | `SimulationPipeline::update()` line 50-53 | **MEDIUM** - Necessary for new buildings; could optimize |
| **VisualFeedback after snapshot** | `GameManager::update()` lines 75-77 | **LOW** - Correct order (presentation follows simulation) |
| **No fixed timestep** | Variable dt with clamp | **LOW** - Acceptable for non-competitive |

---

## 13. CLEAN CODE AUDIT

### Naming
- **Good**: Descriptive names (`PawnWorkSystem`, `ResourceHarvestSystem`, `NavigationAgentComponent`)
- **Consistent**: `System` suffix for gameplay systems, `Component` for data, `Catalog` for immutable data
- **Clear**: `Intent` vs `Event` vs `Order` vs `Component` vocabulary

### Function Size
| Function | Lines | Assessment |
|----------|-------|------------|
| `Navigation::System::plan()` | 270+ | **TOO LONG** - Multiple route stages in one function |
| `PawnWorkSystem::collect()` | 250+ | **TOO LONG** - FSM, targeting, routing all in one |
| `RenderSceneBuilder::build()` | 260+ | **TOO LONG** - Multiple asset types |
| `LdtkWorldLoader::build()` | 50+ | OK - Delegates to helpers |
| `AttackResolver::resolve()` | 80 | OK - Single purpose |
| `EntityMovementResolver::move()` | 60 | OK |

### Class Size
| Class | Lines | Assessment |
|-------|-------|------------|
| `RenderSceneBuilder` | 833 | **TOO LARGE** - Multiple responsibilities |
| `Navigation::System` | 632 | **TOO LARGE** - Pathfinding + ramp logic + movement |
| `LdtkWorldLoader` | 887 | **TOO LARGE** - But mostly parsing helpers |
| `PawnWorkSystem` | 532 | **TOO LARGE** - Worker FSM + targeting + routing |
| `CollisionWorld` | 246 | OK - Complex domain |
| `GameManager` | 305 | **TOO LARGE** - Facade doing too much |
| `GameApplication` | 233 | **TOO LARGE** - App + window + input + UI |

### Nesting Depth
- **Generally shallow** (2-3 levels typical)
- **Exceptions**: `Navigation::System::plan()` has 6+ levels in ramp logic

### Duplication
- **Ramp geometry**: Computed in `LdtkWorldLoader::makeRampGeometry()` AND `RenderSceneBuilder` (for render ramps)
- **Level index parsing**: `parseLevelIndex()` duplicated in `LdtkWorldLoader` and `RenderSceneBuilder`
- **Entity position reading**: `readEntityPosition()` in `LdtkWorldLoader`; similar in `RenderSceneBuilder`

### Magic Numbers
- **`maximumProjectionIterations = 4`** (CollisionWorld) - Named constant, good
- **`maximumStep = 8.0f`** (EntityMovementResolver) - Named in anonymous namespace
- **`cellSize = 8`** (Navigation) - Constant but hardcoded
- **`failedPathRetryDelay = 0.25f`** etc. - Named in anonymous namespace
- **Window 1920x1080** - Hardcoded in `GameApplication.cpp`

### Const Correctness
- **Good**: `const` refs for read-only; `[[nodiscard]]` on queries
- **Issues**: `CollisionWorld::bodies()` returns non-const ref; `EntityRegistry::records()` returns non-const ref

### Error Handling
- **Bool returns**: Most initialization functions return `bool`
- **Logging**: `std::cerr` for errors; `std::cout` for debug
- **No exceptions**: Consistent with game dev practices
- **Missing**: No result types with error info; `bool` loses context

### Header Hygiene
- **Good**: `#pragma once`; forward declarations used (`class CollisionWorld;`)
- **Include cycles**: None detected
- **SFML in headers**: Only where needed (`sf::Vector2f`, `sf::RenderTarget`)

### C++17 Idioms
- **`std::optional`**: Used extensively (good)
- **`std::variant`**: `Intent`, `GameplayEvent` - good
- **Structured bindings**: Used in loops
- **`std::filesystem`**: Used for paths
- **`if (const auto* ptr = std::get_if<...>())`**: Pattern for variant visitation

---

## 14. C++17 QUALITY & MEMORY SAFETY

### RAII Compliance
- **Textures**: `unique_ptr<sf::Texture>` in `WorldTextureStore` - Good
- **Entities**: `unique_ptr<BaseEntity>` in `EntityRegistry` - Good
- **Fonts**: `sf::Font` in `UiAssets` (value) - Good
- **No manual `new`/`delete`** - Good

### Ownership Issues
| Issue | Location | Risk |
|-------|----------|------|
| **`CollisionWorld::bodies()` returns mutable ref** | `CollisionWorld.hpp:35` | **MEDIUM** - External mutation of internal vector |
| **`EntityRegistry::records()` returns mutable ref** | `EntityRegistry.hpp:26` | **MEDIUM** - Allows direct vector manipulation |
| **`BaseEntity*` raw pointers from `find()`** | `EntityRegistry::find()` | **LOW** - Valid only during frame; documented |
| **`CollisionBodyView` holds `CollisionComponent*`** | `CollisionBody.hpp` | **LOW** - View into entity; lifetime tied to frame |

### Lifetime Bugs (Potential)
1. **`CollisionBodyView` pointer to `CollisionComponent`** - If entity removed mid-frame, pointer dangles. **Mitigation**: Entities removed after simulation frame (deferred in `ResourceHarvestSystem` line 209-213)
2. **`NavigationAgentComponent` retains `waypoints`** - Valid until next `plan()`; cleared on cancel
3. **`ResourceAssignmentState` tracks reservations** - Cleared when worker abandons; consistent

### Copy/Move Semantics
- **`BaseEntity`**: Not copyable (has `unique_ptr` members via `optional<Component>`); move not defined
- **`EntityRegistry::Record`**: Move-only (has `unique_ptr`)
- **`Intent`/`Event`**: `std::variant` - trivially copyable
- **`RenderScene`**: Move-only (textures, vectors)

### Undefined Behavior Risks
- **None detected** - No iterator invalidation during iteration (removals deferred)
- **No use-after-free** - `EntityId` validation in `find()`
- **No null deref** - Checks before `entity->component()`

### Performance-Related
- **`EntityRegistry::find()` is O(N)** - Linear search; called frequently
- **`CollisionWorld::rebuildIndex()` O(N)** - Called on every removal
- **`AttackResolver::resolve()` O(N)** - Scans all entities per attack

---

## 15. GAME ARCHITECTURE QUALITY

### Scalability Assessment

| Growth Dimension | Current State | Future Pain Point |
|------------------|---------------|-------------------|
| **Entity types** (26 now) | `EntityKind` enum + `EntityAssemblyCatalog` switch | **HIGH** - Shotgun surgery across 8+ files |
| **Enemy types** | Only `Warrior`, `Lancer` (debug); `AiIntentSystem` hardcoded routes | **HIGH** - No AI behavior system |
| **Weapons/Attacks** | Single `AttackComponent` + `AttackProfile` | **HIGH** - No projectile, no damage types, no abilities |
| **Interactions** | Only resource gather + building | **MEDIUM** - `WorldUiInteraction` hardcoded |
| **Maps** | Single LDtk level; `GameWorld` assumes one level | **MEDIUM** - Multi-level world not supported |
| **Resources** | 3 kinds (Wood, Meat, Gold) | **LOW** - Catalog-based |
| **AI Behavior** | Authored patrol points only | **HIGH** - No behavior trees/FSM |
| **Gameplay States** | MainMenu/Gameplay only | **LOW** - `ApplicationState` extensible |
| **UI** | Screen + World UI separated | **GOOD** - Clean boundary |
| **Animations** | Aseprite-driven; `AnimationPlayback` | **GOOD** - Data-driven |
| **Audio** | **MISSING** - No sound system | **HIGH** - Will need new subsystem |

### Architectural Strengths
1. **Clear simulation/presentation boundary** - `WorldSnapshot` is immutable
2. **Intent/Event architecture** - Decouples input from gameplay logic
3. **Component composition** - Flexible entity assembly via `EntityAssemblyProfile`
4. **Budgeted pathfinding** - Resumable A* with node budget prevents frame spikes
5. **Ramp system** - Sophisticated multi-level navigation (complex but functional)
6. **Data-driven authoring** - LDtk + catalogs for most gameplay values

### Architectural Weaknesses
1. **God classes** (`GameApplication`, `GameManager`, `Navigation::System`, `RenderSceneBuilder`)
2. **No abstraction layers** - Gameplay directly depends on concrete physics/navigation/rendering
3. **`BaseEntity` anemic model** - 22 optional components; no encapsulation
4. **Shotgun surgery for new content** - Adding entity kind touches 8+ files
5. **Missing audio system** - Not designed for
6. **Ramp logic fragmented** - 3+ systems with overlapping concerns

---

## 16. PERFORMANCE AUDIT

### Algorithmic Complexity

| Operation | Complexity | Current Scale | Risk |
|-----------|------------|---------------|------|
| `EntityRegistry::find()` | O(N) | ~50 entities | **LOW** |
| `AttackResolver::resolve()` | O(N) | ~50 entities | **MEDIUM** (scales with enemies) |
| `PawnWorkSystem::collect()` | O(W × T) | ~10 workers, ~20 targets | **LOW** |
| `CollisionWorld::projectPosition()` | O(N) entities + terrain | ~50 bodies | **LOW** |
| `RoutePlanner` dynamic mask | O(N) bodies per search | ~50 bodies | **LOW** (budgeted) |
| A* search | O(nodes) | 256 nodes/frame budget | **GOOD** - Bounded |
| `RenderQueueBuilder` | O(entities + tiles) | ~1000 tiles, ~50 entities | **LOW** |

### Actual Performance Risks

| Risk | Location | Impact | Current Relevance |
|------|----------|--------|-------------------|
| **O(N) entity lookups** | `EntityRegistry::find()` called per intent, per system | Linear scan | **LOW** (N<100) |
| **CollisionWorld rebuilt every frame** | `SimulationPipeline::update()` | O(N) allocation | **MEDIUM** - Could reuse |
| **LDtk parsing at startup** | `LdtkWorldLoader` | One-time; 887 lines | **LOW** |
| **No texture atlas for UI** | `UiAssets` loads individual sprites | Extra draw calls | **LOW** |
| **Ramp stencil pass per frame** | `RampStencilPass::prepare()` | GPU state changes | **LOW** |

### Memory Allocation Patterns
- **Frame allocations**: `IntentBuffer`, `GameplayEventBuffer` (vectors, cleared each frame)
- **Pathfinding**: `RoutePlanner` reuses job buffers (good)
- **Entity spawn**: `EntityFactory::createEntity()` allocates `BaseEntity` + components
- **Pickup drops**: `World::spawn()` allocates new entity at runtime

---

## 17. ERROR HANDLING & ROBUSTNESS

### Error Handling Patterns
| Scenario | Handling | Assessment |
|----------|----------|------------|
| **LDtk load failure** | `bool` return; `std::cerr` log; `main()` returns 1 | **ADEQUATE** |
| **Missing texture** | `WorldTextureStore::loadRequiredTextures()` returns `false` | **WEAK** - No fallback; crash likely |
| **Invalid entity ID** | `EntityRegistry::find()` returns `nullptr`; callers check | **GOOD** |
| **Failed pathfinding** | `RouteSearchStatus::Unreachable` → retry delay → re-acquire | **GOOD** - Graceful degradation |
| **Depleted resource** | `ResourceDepletionPolicy::RemoveEntity` or depleted collider | **GOOD** - Configurable |
| **Out of bounds access** | `Grid::at()` checks bounds; `LevelGrid::inside()` | **GOOD** |
| **Null component access** | `std::optional` + `if (comp)` checks | **GOOD** |

### Robustness Gaps
1. **No validation of LDtk entity references** - `findEntityId()` returns empty `EntityId` but continues
2. **No asset hot-reload / recovery** - Missing texture = crash
3. **No save/load** - Not implemented
4. **Debug-only validation** - `--validate-map` / `--validate-animations` exist but not in main loop

---

## 18. TESTABILITY

### Testable Systems (Low Coupling)
| System | Testability | Reason |
|--------|-------------|--------|
| `AStarPathfinder` | **HIGH** | Pure; takes `LevelGrid` + callbacks |
| `ResourceHarvestSystem` | **MEDIUM** | Takes concrete deps but no SFML |
| `CombatProfileCatalog` | **HIGH** | Pure data lookup |
| `MovementProfileCatalog` | **HIGH** | Pure data lookup |
| `EntityFactory` | **MEDIUM** | Needs `EntityAssemblyProfile` + `EntitySpawn` |

### Difficult to Test (High Coupling)
| System | Blockers |
|--------|----------|
| `GameApplication` | Owns `sf::RenderWindow`, `sf::Clock`, `ScreenUi` |
| `GameManager` | 11 concrete deps; `sf::RenderTarget` in render |
| `WorldRenderer` | `sf::RenderTarget`, `sf::Texture`, `RenderScene` |
| `Navigation::System` | `CollisionWorld`, `Grid`, `RoutePlanner` (all concrete) |
| `CollisionWorld` | `RampTraversalSystem`, `TerrainCollisionPolicy` (concrete) |
| `RenderSceneBuilder` | Parses LDtk `SimpleJson::Value` directly |
| `LdtkWorldLoader` | Parses LDtk JSON; requires file I/O |

### Game Logic vs Rendering Separation
- **EXCELLENT**: Gameplay (`GameSession`, systems) has **ZERO** SFML dependencies
- **Presentation layer** (`WorldSnapshotBuilder`, `VisualFeedbackSystem`, `WorldRenderer`) consumes immutable snapshots
- **UI layer** consumes `WorldUiViewModel` (immutable)

### Recommendation
- Extract interfaces for `CollisionWorld`, `Navigation::System`, `WorldRenderer` to enable unit testing
- Create test fixtures for `GameWorld` with controlled entity sets

---

## 19. ARCHITECTURAL SMELLS

| Smell | Evidence | Location |
|-------|----------|----------|
| **God Object** | `GameApplication` (230 lines, 8 deps), `GameManager` (305 lines, 11 deps), `Navigation::System` (632 lines), `RenderSceneBuilder` (833 lines) | Multiple files |
| **God Component** | `BaseEntity` - 22 optional components, 46 accessors | `BaseEntity.hpp` |
| **Shotgun Surgery** | Adding entity kind requires: `EntityKind`, `EntityAssemblyCatalog`, `EntityAssemblyProfile`, `EntityFactory`, rendering catalogs, collision profile, UI profile | 8+ files |
| **Feature Envy** | `PawnWorkSystem` manipulates `NavigationAgentComponent`, `WorkerComponent`, `OrderComponent`, `MotionComponent` internals | `PawnWorkSystem.cpp` |
| **Inappropriate Intimacy** | `GameManager` reaches into `GameSession` sub-states (`selection`, `buildingPlacement`, `resources`) | `GameManager.cpp` |
| **Primitive Obsession** | `sf::Vector2f` used for position, velocity, direction, size - no domain types | Throughout |
| **Data Clumps** | `EntitySpawn` + `EntityAssemblyProfile` + `EntityPrefabGeometry` all describe entity creation | `MapRuntime.hpp`, `EntityAssemblyProfile.hpp` |
| **Long Method** | `Navigation::System::plan()` (270 lines), `PawnWorkSystem::collect()` (250 lines), `RenderSceneBuilder::build()` (260 lines) | Multiple files |
| **Large Class** | `Navigation::System` (632), `RenderSceneBuilder` (833), `LdtkWorldLoader` (887) | Multiple files |
| **Hidden Dependency** | `GameManager::rebuildSnapshot()` calls `m_visualFeedback.apply()` which mutates snapshot | `GameManager.cpp:153` |
| **Anemic Domain Model** | `BaseEntity` is pure data; all behavior in systems | `BaseEntity.hpp` |
| **Tight Coupling** | Gameplay systems → concrete `CollisionWorld`, `Navigation::System` | `SimulationPipeline.cpp` |

---

## 20. PRIORITIZED FINDINGS

### Prioritized Issues Table

| Severity | Issue | Location | Category | Why Problem | Evidence | Impact | Architectural Direction |
|----------|-------|----------|----------|-------------|----------|--------|------------------------|
| **CRITICAL** | God Objects: `GameApplication`, `GameManager`, `Navigation::System`, `RenderSceneBuilder` | Multiple | Architecture | Central bottlenecks; any change ripples; hard to test | Class sizes 230-833 lines; 8-11 deps each | Blocks scaling; high defect risk | Extract coordinators; split responsibilities |
| **CRITICAL** | No Dependency Inversion: Gameplay → concrete `CollisionWorld`, `Navigation::System`, `WorldRenderer` | `SimulationPipeline`, `PawnWorkSystem`, `GameManager` | Coupling | Can't test gameplay in isolation; can't swap implementations | 6+ systems take `CollisionWorld&` directly | Prevents unit testing; locks architecture | Introduce interfaces for physics/navigation/rendering |
| **HIGH** | Anemic `BaseEntity` with 22 components | `BaseEntity.hpp` | OOP Design | No encapsulation; systems reach into internals; violates ISP | 46 accessor methods; every system includes it | Maintenance burden; coupling | Capability-based component queries; hide components |
| **HIGH** | Shotgun Surgery for new content | `EntityAssemblyCatalog`, `EntityKind`, rendering catalogs, collision, UI | Extensibility | Adding entity touches 8+ files; error-prone | 26 entity kinds in hardcoded array | Slow feature velocity | Data-driven entity definitions; plugin architecture |
| **HIGH** | Ramp logic fragmented across 3 systems | `RampTraversalSystem`, `RampCollisionPolicy`, `Navigation::System` | Correctness | Inconsistent behavior risk; hard to verify | Ramp entry in Navigation; collision in Physics; rendering separate | Subtle bugs; ramp edge cases | Unified ramp authority; single source of truth |
| **HIGH** | `RenderSceneBuilder` parses LDtk JSON | `RenderSceneBuilder.cpp` (833 lines) | Separation | Rendering coupled to authoring format; violates layering | Direct `SimpleJson::Value` parsing | Blocks authoring format changes | Move LDtk parsing to `Map`; pass DTOs to rendering |
| **MEDIUM** | O(N) entity scans in hot paths | `AttackResolver::resolve()`, `EntityRegistry::find()` | Performance | Scales poorly with entity count | Linear search in attack, find, collision | Frame time growth | Spatial index / entity archetype queries |
| **MEDIUM** | Attack system not extensible | `AttackComponent`, `AttackResolver`, `ActionSystem` | Extensibility | Single attack type; no projectiles, damage types, abilities | `AttackEffectKind::Knockback` only | Major refactor needed for combat | Component-based attack system; effect pipeline |
| **MEDIUM** | `CollisionWorld::bodies()` returns mutable ref | `CollisionWorld.hpp:35` | Encapsulation | External mutation breaks invariants | `RoutePlanner` iterates bodies directly | Potential corruption | Return const view; provide query methods |
| **MEDIUM** | No audio system | N/A | Completeness | SFML audio DLLs present but unused | 6 DLLs checked in; no sound code | Feature gap | Design audio subsystem with event integration |
| **LOW** | Hardcoded SFML path / DLLs in repo | `.vcxproj`, `validate.bat`, repo root | Portability | Not portable; binary bloat | `C:\SFML-3.1.0` hardcoded | Build friction | Document env; use package manager |
| **LOW** | Magic numbers in window size, grid size | `GameApplication.cpp:16-17`, `Navigation::cellSize` | Maintainability | Hard to configure | 1920x1080, 8px grid | Minor | Constants file / config |

---

### Top 10 Issues (Ranked)

| Rank | Issue | Why It Matters | Future Problem | Conceptual Fix |
|------|-------|----------------|----------------|----------------|
| **1** | **God Objects** (`GameApplication`, `GameManager`, `Navigation::System`, `RenderSceneBuilder`) | Central bottlenecks; any change touches them; untestable | Adding features becomes slower; bugs cascade | Split: `ApplicationController` (window/input), `GameCoordinator` (session), `PathfindingCoordinator` (high-level), `RenderSceneDirector` (builder) |
| **2** | **No Dependency Inversion** (Gameplay → concrete Physics/Navigation/Rendering) | Gameplay logic cannot be unit tested; locked to implementations | Can't test AI, combat, movement without full engine | Define `ICollisionWorld`, `INavigationSystem`, `IRenderer` interfaces; inject into `SimulationPipeline` |
| **3** | **Anemic `BaseEntity`** (22 components, 46 getters) | Violates encapsulation & ISP; every system couples to all components | Adding component = recompile all systems; no invariants | Capability queries: `entity.tryGet<Component>()`; component bags per archetype |
| **4** | **Shotgun Surgery for Content** (8+ files per entity kind) | Slow iteration; high error rate; inconsistent defaults | Content pipeline doesn't scale; designer unfriendly | Data-driven entity definitions (JSON/TOML); single `EntityDefinition` asset |
| **5** | **Fragmented Ramp Logic** (3+ systems) | Highest-risk subsystem; inconsistent behavior; hard to debug | Ramp bugs block multi-level gameplay | Single `RampAuthority` owning traversal, collision, navigation portal logic |
| **6** | **Rendering Parses Authoring Format** (`RenderSceneBuilder` reads LDtk) | Violates layering; rendering depends on LDtk schema | Map format change breaks renderer | `Map` layer produces `RenderSceneInput` DTO; `RenderSceneBuilder` consumes DTO |
| **7** | **Attack System Not Extensible** (knockback only, single target kind) | Combat cannot evolve; no abilities, projectiles, status effects | Major rewrite when adding magic/ranged/status | `AttackComponent` → `AbilityComponent`; effect pipeline; target filters |
| **8** | **O(N) Entity Scans in Hot Paths** (`AttackResolver`, `EntityRegistry::find`) | Frame time grows linearly with entity count | 500+ entities = measurable lag | Spatial hash / archetype iteration; `EntityRegistry` index by component mask |
| **9** | **Missing Audio System** | SFML audio available but unused; no event integration | Late integration = architectural mismatch | `AudioSystem` consuming `GameplayEventBuffer`; `SoundCatalog` in Bootstrap |
| **10** | **CollisionWorld Mutable Exposure** (`bodies()` returns non-const ref) | Breaks encapsulation; external code can corrupt physics state | Silent corruption hard to debug | Return `span<const CollisionBodyView>`; provide `query()` methods |

---

## 21. FINAL ARCHITECTURE ASSESSMENT

### Category Scores (1-10)

| Category | Score | Evidence |
|----------|-------|----------|
| **OOP Design** | **5/10** | Good composition, but `BaseEntity` anemic god-component; God Objects; no polymorphism where needed |
| **SOLID** | **4/10** | SRP violated in 5+ classes; OCP poor (shotgun surgery); DIP violated (concrete deps); ISP violated (`BaseEntity`) |
| **Clean Code** | **6/10** | Good naming, const-correctness, C++17 idioms; but 4 methods >250 lines, 5 classes >500 lines |
| **C++17 Quality** | **8/10** | Excellent RAII, `optional`/`variant`, structured bindings, move semantics; no UB detected |
| **Memory Safety** | **8/10** | Unique ownership throughout; deferred removal; no raw owning pointers; minor encapsulation leaks |
| **Resource Management** | **6/10** | Clear ownership, validation at startup; but hardcoded paths, no fallback, no audio |
| **Rendering Architecture** | **7/10** | Clean sim/render boundary; immutable snapshots; but `RenderSceneBuilder` parses LDtk (layering violation) |
| **Collision Architecture** | **6/10** | Authoritative `CollisionWorld`; good projection; but ramp logic fragmented; mutable exposure |
| **Pathfinding Architecture** | **7/10** | Budgeted resumable A*; cached surfaces; good retry logic; but monolithic `Navigation::System` |
| **Attack/Interaction Architecture** | **5/10** | Clean intent→event flow; but attack not extensible, O(N) scan, interaction hardcoded to pawns |
| **Game Loop** | **8/10** | Clear frame order in `SimulationPipeline`; correct sim/render separation; fixed dt clamp |
| **Coupling** | **4/10** | High coupling in core cluster; concrete deps throughout gameplay; `GameManager` fan-in/out high |
| **Cohesion** | **5/10** | Systems generally cohesive; but `PawnWorkSystem`, `Navigation::System`, `RenderSceneBuilder` do too much |
| **Testability** | **5/10** | Gameplay logic separable from rendering; but no interfaces for physics/navigation; `GameManager` untestable |
| **Performance** | **7/10** | Budgeted pathfinding; no frame allocations in hot path; O(N) scans acceptable at current scale |
| **Extensibility** | **4/10** | Shotgun surgery for content; attack/interaction not extensible; no audio; ramp logic rigid |

### Summary Answers

**1. Strongest part**: The **simulation/presentation boundary** (`WorldSnapshot`, `GameplayEvent`, `VisualFeedbackSystem`) and the **budgeted, resumable pathfinding** with ramp portal support. The intent/event architecture cleanly separates input from gameplay logic.

**2. Weakest part**: **God Objects** (`GameApplication`, `GameManager`, `Navigation::System`, `RenderSceneBuilder`) combined with **zero dependency inversion** - gameplay systems directly depend on concrete physics/navigation/rendering implementations, making testing impossible and changes risky.

**3. Biggest architectural risk**: **Ramp system fragmentation** across `Navigation::System`, `RampTraversalSystem`, `RampCollisionPolicy`, and `RampOcclusionComposer`. A change in one can silently break another; this is the highest-complexity subsystem with distributed ownership.

**4. What to refactor first**: 
1. Extract `ICollisionWorld` / `INavigationSystem` interfaces and inject into `SimulationPipeline`
2. Split `Navigation::System` into `RoutePlanner` (pathfinding), `RampTraversalController` (ramp state), `MovementDirector` (direction calculation)
3. Move LDtk parsing out of `RenderSceneBuilder` into `Map` layer

**5. What NOT to refactor yet**:
- `EntityRegistry` / `BaseEntity` component storage (works; refactor only if archetype queries needed)
- `SimulationPipeline` frame order (correct; explicit and visible)
- `WorldSnapshotBuilder` / `VisualFeedbackSystem` (clean boundary)
- A* pathfinding core (solid; budgeted, resumable)

**6. Good design decisions**:
- Intent/Event architecture (not command pattern)
- Immutable presentation snapshots
- Component assembly via `EntityAssemblyCatalog` (composition root)
- Budgeted pathfinding with node limits
- LDtk as authoritative authoring source
- Separation of Screen UI vs World UI

**7. Will become problematic**:
- Adding enemy types / AI behaviors (no behavior system)
- Adding attack varieties (melee, ranged, projectile, AoE, status effects)
- Multi-map / scene support (single `GameWorld` assumes one map)
- Audio integration (no event consumer)
- Save/load (no serialization)
- 500+ entities (O(N) scans, linear registry lookup)

**8. Appropriate for small/medium game?** **YES** - For a 1-3 person team building a single-map RTS/tactical game, the architecture is **appropriately scoped**. The component system, intent/event flow, and budgeted pathfinding are production-quality. The God Objects are manageable at this scale.

**9. Recommended architectural evolution (3 stages)**:

| Stage | Focus | Key Changes |
|-------|-------|-------------|
| **Stage 1** (Now) | **Testability & Coupling** | Extract `ICollisionWorld`, `INavigationSystem`, `IRenderer` interfaces; inject into `SimulationPipeline`; split `GameManager` into `GameCoordinator` + `PresentationCoordinator` |
| **Stage 2** (Content Growth) | **Data-Driven Content** | Replace `EntityAssemblyCatalog` hardcoded array with `EntityDefinition` assets (JSON); unify ramp authority; add `AudioSystem` consuming `GameplayEventBuffer` |
| **Stage 3** (Scale) | **Performance & Extensibility** | Archetype-based entity iteration (component masks); spatial index for collision/attack queries; ability/component-based attack system; multi-scene `GameWorld` support |

---


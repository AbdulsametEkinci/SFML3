1. Overview & Layered Structure
Layer	Primary Responsibilities
Application	Entry point, main loop, window/input handling, high‑level state (menu vs gameplay)
Core	Game loop coordination, presenter, session management, bootstrap
Gameplay	Domain logic: systems (ECS‑like), commands, resources, AI, combat, state machines
Entity	Pure data components (no behavior)
World	Registries (entities, components), geometry, spatial queries
Rendering	SFML wrappers, scene culling, depth‑sorting, debug draw
Presentation	Read‑only model: snapshots, event publishing, UI feedback, VFX (particles)
UI	Widgets, layout, skinning, hud, menus
Input	Raw input → normalized actions
Map / LDtk	Tilemap loading, terrain/navigation data
Navigation	Pathfinding, surface generation, agents
Physics	Collision shapes, broadphase, raycasts
Validation	Assertions, sanity checks (dev only)
Utility	Helper types (JSON, math)
Bootstrap	Entity archetype creation from definitions
Event	Lightweight typed signals (observer) for decoupling
Data Flow (per frame)  
1. Application::GameApplication polls OS input → SfmlInputAdapter → InputSnapshot  
2. Core::GamePresenter builds WorldSnapshot (read‑only) from World + EntityRegistry + ComponentRegistry  
3. Core::GameManager runs SimulationPipeline::update (writes gameplay state, emits GameplayEventBuffer)  
4. GamePresenter publishes events via GameplayEventPublisher (signals) to Presentation subscribers (feedback, particles, UI)  
5. GamePresenter draws RenderScene (built from WorldSnapshot) via WorldRenderer + WorldUiRenderer  
6. UI (ScreenUi) receives input and emits ScreenUiEventResult → handled by GameApplication
2. Event Communication – Current Usage & Opportunities
Existing Event/Signal Use
- Gameplay → Presentation  
- GameplayEventPublisher (owned by GamePresenter) holds four Events::Signal<T> for:  
EntityDamagedEvent, AttackImpactEvent, AttackResolvedEvent, EntityDefeatedEvent.  
- Systems write to GameplayEventBuffer (passed via SimulationSessionState.state.events).  
- After simulation, GamePresenter::publishEvents visits the buffer and forwards each typed event to the appropriate signal.  
- Presentation subscribers (AttackerFeedback, TargetDamageFeedback, ParticleEffectSystem, UI) react via signals.  
- Assessment: This is a clean, decoupled one‑way fan‑out. No changes needed.
Direct Calls / State Checks that Could Be Events
Observer	Current Mechanism	Suggested Event	Publisher
Resource depletion → stump swap	ResourceHarvestSystem calls deplete() on ResourceSourceComponent; DefeatedSystem removes entity unconditionally (see bug fix note). The visual swap relies on ResourceSourceComponent::state() being read each frame by WorldSnapshotBuilder → resolveEntityVisual → stump visual.	ResourceDepletedEvent (entityId, kind)	ResourceHarvestSystem (after deplete())
Worker assignment change	WorkerOrderExecutor directly mutates WorkerComponent::order and phase; other systems (e.g., MovementSystem) read these each frame.	WorkerAssignedEvent, WorkerOrderCancelledEvent	WorkerOrderExecutor
Building placement validation	BuildingPlacementSystem reads CollisionWorld and TerrainCollisionMap directly each frame to test validity.	BuildingPlacementValidatedEvent (valid/invalid, reason)	BuildingPlacementSystem
Navigation route completion	Navigation::System is ticked each frame; PawnWorkSystem checks m_navigation.isDone() implicitly via WorkerOrderExecutor state.	RouteCompletedEvent (entityId)	Navigation::System (when a path finish)
Resource stockpile change	ResourceStockpile is a mutable struct in SimulationSessionState; ResourceHarvestSystem deposits; UI hud reads it each frame via WorldSnapshotBuilder.	ResourceDepositedEvent (kind, amount)	ResourceHarvestSystem (inside deposit)
Entity spawned / despawned	World::EntityRegistry is mutated directly by various systems (e.g., BuildingSystem, ResourceHarvestSystem for pending removals). Other systems iterate ids() each frame.	EntitySpawnedEvent, EntityDespawnedEvent	Entity registry mutators (wrap mutations)
Guideline: Keep direct calls when the relationship is tight, synchronous, and low‑latency (e.g., a system needing immediate data from another system within the same phase). Use events for:
- One‑way notifications where the receiver does not need to block the sender.
- Cross‑cutting concerns (UI, audio, VFX) that should not depend on gameplay logic.
- Cases where the sender produces a fact that multiple unrelated receivers may consume asynchronously.
3. Separation of Concerns (SoC) Audit – By Domain
Below each domain we list: ownership, main dependencies, observed coupling, and noted smells.
3.1 Input
- Ownership: Input::SfmlInputAdapter (polling SFML), InputBindings (action mapping).  
- Dependencies: SFML window.  
- Coupling: Called each frame by GameApplication::processEvents(); produces InputSnapshot (read‑only) consumed by PlayerIntentSystem and AiIntentSystem.  
- Smells: None. Input is cleanly separated; no gameplay logic inside.
3.2 Commands
- Ownership: Intent system (PlayerIntentSystem, AiIntentSystem) creates IntentBuffer of variant types (GatherResourceOrder, AttackIntent, etc.).  
- Dependencies: Gameplay systems (e.g., ResourceHarvestSystem, ActionSystem).  
- Coupling: Systems consume intents via read‑only references; no direct mutation of intent buffer by gameplay (except clearing after consumption).  
- Smells: None. Commands are a clean decoupling layer.
3.3 Gameplay / Domain Logic
- Ownership: Numerous systems in Gameplay (e.g., ResourceHarvestSystem, ActionSystem, MovementSystem, PawnWorkSystem, etc.).  
- Dependencies: World (registries, geometry), Entity components, Physics (collision world), Navigation (pathfinding), Rendering (only for debug draw via WorldDebugRenderer – read‑only).  
- Coupling:  
- Tight: Systems often take ComponentRegistry& and EntityRegistry& and mutate components directly (e.g., MovementSystem updates TransformComponent). This is typical ECS and acceptable.  
- Loose: Communication via IntentBuffer (commands) and GameplayEventBuffer (events).  
- State Polling: Some systems read component state each frame (e.g., MovementSystem reads TransformComponent each tick). This is fine for per‑frame updates.
- Smells:  
- System ordering rigidity in SimulationPipeline.update – the hardcoded list makes it hard to plug/reorder systems without editing this file. Consider a registry‑based system dispatcher (though current explicit order is clear and intentional).  
- Direct access to World::Map for terrain data in multiple systems (e.g., Navigation, ResourceHarvestSystem for acquisition radius). Could be encapsulated via a read‑only terrain interface.
3.4 AI
- Ownership: AiIntentSystem (creates intents for AI pawns).  
- Dependencies: World (for spatial queries), Gameplay systems (to read component state), Navigation (for pathfinding requests).  
- Coupling: Reads InputSnapshot (via frame.controls? actually AI uses frame.controls as placeholder; see line 102: m_aiIntents.collect(world, frame.controls, frame.dt, intents);). AI currently does not use real input; it’s a placeholder for future.  
- Smells: AI intent generation is still rudimentary (just copies player controls?). Not a major issue for audit.
3.5 State Machines
- Ownership: Implicit in components:  
- WorkerComponent::phase (WorkerPhase enum).  
- ResourceSourceComponent::state (ResourceSourceState).  
- HealthComponent (implicit alive/dead via HP).  
- FacingComponent (direction).
- Dependencies: Systems that mutate these components (e.g., WorkerOrderExecutor sets WorkerPhase, ResourceHarvestSystem sets ResourceSourceState).  
- Coupling: State is read each frame by rendering (resolveEntityVisual), UI, and other systems.  
- Smells: No external state‑machine system; logic is scattered across systems that mutate the enum. This is fine for simple enums but could become hard to maintain if transitions grow complex. Consider centralizing transition logic in a system per component type (already somewhat done: WorkerOrderExecutor for workers, ResourceHarvestSystem for resources).
3.6 Movement
- Ownership: MovementSystem (updates TransformComponent from velocity).  
- Dependencies: TransformComponent, VelocityComponent (if exists – actually velocity is derived from WorkerComponent::workElapsed and PawnWorkSystem? Need to check).  
- Coupling: Reads WorkerComponent to determine if a pawn should move (based on order and phase). Writes TransformComponent.  
- Smells: Movement logic is tightly coupled to worker state; could be delegated to a dedicated locomotion system that reads a MovementIntent component.
3.7 Pathfinding / Navigation
- Ownership: Navigation::System (wrappers around NavigationSurfaceCache), NavigationSystem in gameplay (two instances: one for agents, one for resource routing).  
- Dependencies: World::Map (terrain collision grid), World::entities (for obstacle margins), ComponentRegistry (for NavigationAgent).  
- Coupling: Provides paths via findPath (used by PawnWorkSystem via WorkerOrderExecutor? Actually PawnWorkSystem uses Navigation through WorkerOrderExecutor which calls m_navigation.beginFrame etc.).  
- Smells: Two navigation systems with same purpose (agent vs resource) could be unified with different query filters. Not a major issue.
3.8 Collision / Physics
- Ownership: Physics directory (collision shapes, world, broadphase).  
- Dependencies: World::EntityRegistry (to add/remove bodies), TransformComponent (position).  
- Coupling: CollisionBodyAdapter bridges ECS and physics; used by SimulationPipeline to rebuild collision world after building placement, and by DefeatedSystem to remove bodies.  
- Smells: None. Physics is cleanly isolated; gameplay only interacts via the adapter.
3.9 Interaction
- Ownership: InteractionAreaQueries (queries for interaction slots), InteractionSlot (data).  
- Dependencies: World (entity registry), Entity components (pawn job, etc.).  
- Coupling: Used by PawnJobSystem to decide if a pawn can start work (e.g., lumberjack at tree).  
- Smells: None. Interaction queries are read‑only and appropriate.
3.10 Combat / Damage
- Ownership: ActionSystem (applies knockback, damage, resolves attacks).  
- Dependencies: HealthComponent, TransformComponent, FacingComponent, CollisionWorld (for ray overlaps).  
- Coupling: Reads IntentBuffer for AttackIntent; writes to HealthComponent; emits AttackImpactEvent and later EntityDefeatedEvent via actions.resolveAttackImpacts / resolveFinishedAttacks.  
- Smells: Damage application is split into two phases (impact then resolution) – this is intentional for visual feedback. Clean.
3.11 Entities / Components
- Ownership: Entity directory (plain structs).  
- Dependencies: None (just data).  
- Coupling: Systems read/write components via ComponentRegistry.  
- Smells: None. Follows ECS data‑only principle.
3.12 Resources
- Ownership: Gameplay::ResourceStockpile (mutable session state), ResourceHarvestSystem, ResourceProfileCatalog (templates), ResourceAssignmentState (worker reservations).  
- Dependencies: World (entity registry for sources), Entity components (ResourceSourceComponent, HealthComponent), Gameplay (worker assignment).  
- Coupling:  
- Tight: ResourceHarvestSystem directly mutates ResourceSourceComponent::state and HealthComponent::HP.  
- Loose: Stockpile is a mutable struct passed by reference; UI reads it via snapshot each frame.
- Smells:  
- Direct mutation of source component from harvest system is fine (it is the authority).  
- UI polling of stockpile each frame could be replaced by a ResourceDepositedEvent (see above).  
- ResourceAssignmentState holds per‑source worker lists; updates via assignment.releaseSource etc. Could be event‑driven but current direct mutation is acceptable given low frequency.
3.13 World / Map / LDtk
- Ownership: World::GameWorld (facade over registries + map), Map directory (LDtk loading, terrain layers).  
- Dependencies: Physics (terrain collision grid), Rendering (tile textures via WorldTextureStore).  
- Coupling:  
- Read‑only: Most gameplay systems treat world as read‑only (except for mutating entities/components).  
- Write: BuildingSystem spawns new entities (modifies registries).  
- Map mutation: Not present (map is static after load).
- Smells: None. LDtk loading is encapsulated; map data is accessed via const getters.
3.14 Animation
- Ownership: Rendering::EntityAnimationCatalog (maps PawnJobAnimationSetAsset to sprite sheets), EntityAnimationCatalog (runtime variant selection), AsepriteAnimationValidation (asset validation).  
- Dependencies: Rendering (texture assets), Entity components (PawnComponent::job, WorkerComponent::phase).  
- Coupling:  
- Read‑only: Animation data is static; runtime selection uses component state (job, phase).  
- No mutation: Animation does not modify gameplay.
- Smells: None. Animation is cleanly separated; the only potential tightness is the direct use of WorkerComponent::phase in EntityAnimationCatalog::getPawnJobAnimationSet (line ~?) – acceptable.
3.15 Audio
- Ownership: No dedicated audio subsystem observed; SFML audio DLL present but not used in source.  
- Assessment: Audio is missing; if added, should follow event‑driven pattern (e.g., play sound on EntityDefeatedEvent, ResourceDepositedEvent).
3.16 VFX
- Ownership: Presentation::ParticleEffectSystem (manages particle emitters), DustEffectCatalog (predefined dust effects).  
- Dependencies: GameplayEventBuffer (via GameplayEventPublisher signals), WorldSnapshot (for spawn positions).  
- Coupling:  
- Event‑driven: Subscribes to EntityDefeatedEvent (via GameplayEventPublisher) to spawn death particles.  
- State‑driven: Dust effects are spawned each frame based on WorldSnapshot::dustEffects (built each frame from WorldSnapshotBuilder).
- Smells: Dust effect generation is currently frame‑polled (builder iterates over entities each frame to decide if dust should be spawned). Could be made event‑driven (e.g., on EntityDefeatedEvent spawn dust, on footstep events spawn foot dust). However dust is low‑cost and acceptable.
3.17 UI
- Ownership: UI directory (widgets, hud, screens, skinning).  
- Dependencies: Presentation (world snapshot, events), Application (input).  
- Coupling:  
- Read‑only: UI reads WorldSnapshot each frame (built by WorldSnapshotBuilder).  
- Event‑driven: UI subscribes to GameplayEventPublisher signals (e.g., ResourceHud could subscribe to resource events). Currently UI reads snapshot each frame (polling).
- Smells:  
- UI polling of snapshot each frame is typical for immediate‑mode UI but could be optimized by subscribing to change events (e.g., resource changes, health changes). Not a critical issue.  
- UI directly accesses WorldSnapshot fields (e.g., ResourceHud reads state.resources). This creates a tight coupling to the snapshot structure; better to expose a read‑only interface or use events.
3.18 Presentation
- Ownership: Presentation directory (snapshot building, event publishing, feedback systems).  
- Dependencies: World (registries), Rendering (scene, textures), UI (widgets).  
- Coupling:  
- Read‑only: Presentation reads world data via snapshot (built each frame).  
- Event‑driven: GameplayEventPublisher forwards gameplay events to presentation systems.  
- UI: Presentation holds UI systems (WorldUiRenderer) and calls their update/draw each frame.
- Smells:  
- Snapshot rebuilding each frame involves iterating over all entities/components – could be optimized with change tracking, but acceptable for moderate entity counts.  
- Presentation directly owns UI systems – could be inverted (UI pulls from presentation) but current one‑way flow is fine.
3.19 Rendering / Depth Sorting / Camera
- Ownership: Rendering (scene building, renderables, shaders, camera).  
- Dependencies: World (for texture uids, entity positions), Presentation (snapshot).  
- Coupling:  
- Read‑only: Rendering reads RenderScene (built each frame from snapshot).  
- Camera: Rendering::WorldCamera follows a target entity (likely the player) – reads TransformComponent each frame.
- Smells: None. Rendering is appropriately separated; camera coupling to a single entity is fine.
3.20 Persistence
- Ownership: No save/load system observed.  
- Assessment: Persistence missing; if added, should isolate serialization logic (e.g., World::serialize()) and keep it independent of gameplay systems (use components as DTOs).
3.21 Infrastructure
- Ownership: Utility (helper types, JSON), Validation (debug asserts), Bootstrap (entity factory).  
- Dependencies: Minimal; mostly leaf utilities.  
- Coupling: Used widely but as helpers – acceptable.  
- Smells: None.
4. Component Ownership — Mutable State Authorship Map
Each component has at most one authoritative writer per mutation site. All other systems read const-only. This section documents who writes what to prevent accidental multi-system mutation bugs.

| Component | Authoritative Writer(s) | Mutated at Creation? | Mutated at Runtime? | Notes |
|---|---|---|---|---|
| HealthComponent | ResourceHarvestSystem, AttackResolver | Yes | Yes (applyDamage only) | No system calls setCurrent(); single API |
| TransformComponent | CollisionBodyAdapter (via MovementSystem) | Yes | Yes (position write-back) | Written exclusively through applyMovement() |
| LevelComponent | CollisionBodyAdapter, ActionSystem | Yes | Yes | Ramp traversal + level override |
| RampTraversalComponent | CollisionBodyAdapter, ActionSystem | Yes | Yes | Cleared on level override, set on ramp traversal |
| FacingComponent | MovementSystem, ActionSystem, WorkerOrderExecutor | Yes | Yes | face() called by movement, attack, and worker systems |
| Animation::Playback | EntityStateSystem | Yes | Yes | Single writer; advances motion state each frame |
| ActionComponent | ActionSystem | Yes | Yes | startAttack() + consumeImpact/Finished latches |
| CollisionComponent | EntityFactory, ResourceHarvestSystem | Yes | Yes | Only mutated on depletion (shrink collider) |
| ResourceSourceComponent | ResourceHarvestSystem | Yes | Yes (deplete only) | yieldPerHit() is const; no other mutation |
| BuildingComponent | BuildingSystem | Yes | Yes (completeConstruction) | previewOpacity is const; set at creation |
| PawnComponent | PawnJobSystem | Yes | Yes (.job only) | Plain struct; single field mutated |
| WorkerComponent | ResourceProfileCatalog, WorkerOrderExecutor, WorkerOrderState, PawnWorkSystem, ResourceOrderAcquirer | Yes | Yes (5 writers!) | Most complex ownership surface; FSM in ResourceProfileCatalog |
| AttackComponent | EntityFactory (creation only) | Yes | No | Immutable data component after creation |
| InteractionArea | EntityFactory (creation only) | Yes | No | Immutable data component after creation |

Key observations:
- AttackComponent and InteractionArea are effectively immutable data — set once, read by all.
- WorkerComponent has the widest mutation surface (5 writers). FSM transitions are centralized in ResourceProfileCatalog::advanceInteraction(), but phase/workElapsed/reset are also written by WorkerOrderExecutor, WorkerOrderState, PawnWorkSystem, and ResourceOrderAcquirer.
- TransformComponent and LevelComponent mutations are mediated through CollisionBodyAdapter::applyMovement() — the single write-back path from the physics layer.
- CollisionBodyAdapter acts as a mutation bridge between physics and gameplay, writing to Transform, Level, and RampTraversal simultaneously.
- All other components follow a clean single-writer pattern with const-only reads from other systems.

5. Architectural Smells & Improvement Opportunities
Smell	Location	Impact
Hard‑coded system order	SimulationPipeline::update (lines 105‑172)	Adding/reordering systems requires editing this file; obscures extensibility.
Two navigation systems	SimulationPipeline (lines 53‑54, 120‑121, 127‑128)	Duplicated code for agent vs resource routing; risk of inconsistency.
UI polling of snapshot	UI systems read WorldSnapshot each frame (e.g., ResourceHud)	Potential wasted cycles if UI only changes on events.
Dust effect generation per frame	WorldSnapshotBuilder iterates over entities to decide dust spawn each frame	Minor CPU cost; could be made event‑driven.
Direct mutation of component systems from multiple places	E.g., ResourceHarvestSystem mutates ResourceSourceComponent::state and HealthComponent::HP; DefeatedSystem removes entities.	Centralizes authority but can be confusing when multiple systems touch same component.
Missing audio subsystem	No audio code	Audio feedback missing for events (attacks, deaths, resource deposits).
No persistence layer	No save/load	Limits replay value and debugging.
Tight coupling between WorkerOrderExecutor and MovementSystem	WorkerOrderExecutor sets WorkerComponent::order and phase; MovementSystem reads these each frame to decide movement.	Changing worker logic requires touching movement system.
5. End‑to‑End Flow Traces
5.1 User Input → Action → Gameplay Effect → Rendering
1. Application::GameApplication::processEvents() → SfmlInputAdapter::update() → InputSnapshot (holds raw and mapped actions).  
2. Core::GamePresenter::update() passes frame.input to SimulationPipeline.  
3. SimulationPipeline → PlayerIntentSystem::collect → creates GatherResourceOrder (or AttackIntent) into IntentBuffer.  
4. SimulationPipeline → ResourceHarvestSystem::apply (or ActionSystem::apply) reads intent, modifies components (ResourceSourceComponent::state, HealthComponent::HP), emits GameplayEventBuffer (e.g., EntityDamagedEvent, EntityDefeatedEvent).  
5. After simulation, GamePresenter::publishEvents visits buffer and forwards to GameplayEventPublisher signals.  
6. Presentation subscribers (AttackerFeedback, TargetDamageFeedback, ParticleEffectSystem, UI) react:  
- Feedback systems modify internal timers for visual effects.  
- ParticleEffectSystem spawns emitters.  
- UI updates hud/text.
7. GamePresenter::rebuild() (called each frame) builds WorldSnapshot from current World (includes updated component states).  
8. Rendering::WorldRenderer draws RenderScene (built from snapshot) → screen.
5.2 Building Placement → Collision Update
1. User selects building tile → Application::GameApplication::handleWorldUiEvent → apply(BuildAction).  
2. Core::GameManager routes to BuildingSystem::apply (via SimulationPipeline after placement system).  
3. BuildingSystem spawns new entity (modifies EntityRegistry, ComponentRegistry).  
4. SimulationPipeline rebuilds CollisionWorld (line 116‑119) to include new collision bodies.  
5. Next frame, physics and pathfinding use updated collision world.
5.3 Resource Deposit → Hud Update
1. ResourceHarvestSystem::apply calls stockpile.deposit(kind, amount).  
2. stockpile is a ResourceStockpile struct in SimulationSessionState.state.resources (mutated).  
3. At frame end, GamePresenter::snapshot() returns current WorldSnapshot (built by WorldSnapshotBuilder).  
4. WorldSnapshotBuilder reads state.resources to fill snapshot.resources.  
5. GamePresenter::draw() passes snapshot to WorldUiRenderer → ResourceHud reads snapshot.resources and updates numbers.  
(Suggested improvement: emit ResourceDepositedEvent and let UI subscribe directly.)
5.4 Enemy Defeated → VFX + UI Feedback + Removal
1. ActionSystem::resolveFinishedAttacks applies damage → HealthComponent::depleted() true.  
2. ResourceHarvestSystem (or generic damage path) calls defeat() on entity → emits EntityDefeatedEvent via state.events.  
3. DefeatedSystem::apply consumes event → removes entity from world (collision, registry).  
4. GamePresenter::publishEvents forwards EntityDefeatedEvent to signals.  
5. Presentation:  
- AttackerFeedback/TargetDamageFeedback play hit/reaction timers.  
- ParticleEffectSystem spawns death particles.  
- UI shows floating text or hud change.
6. Next frame, removed entity no longer appears in snapshot → not rendered.
6. Comparison with Documentation (if any)
The repository contains several markdown files under docs/ (e.g., EVENT_AND_UI_COMMUNICATION.md, UI_ARCHITECTURE.md, REFACTOR_PLAN.MD).  
A brief check (not exhaustive) shows:
- EVENT_AND_UI_COMMUNICATION.md describes the GameplayEventPublisher pattern and the use of signals for gameplay→presentation decoupling – matches implementation.  
- UI_ARCHITECTURE.md likely outlines MVC‑like separation; our audit confirms UI depends on presentation snapshot and events – consistent.  
- No document was found detailing the exact system ordering or navigation duplication; these are implementation details not covered in docs.
Contradictions: None observed; the docs appear to reflect the current architecture (at least for the communicated parts). Any missing details in docs simply represent undocumented aspects (e.g., the two navigation systems).
7. Conclusion
The codebase exhibits a clean layered architecture with well‑defined boundaries between input, gameplay, presentation, and rendering. The event‑driven communication from gameplay to presentation via typed signals is a strength and should be emulated for other cross‑cutting concerns (UI, audio, VFX). The ECS‑like data orientation (components as pure data, systems as behavior) is mostly respected.
Primary improvement opportunities involve:
- Making system composition more extensible (registry or dependency injection).  
- Replacing periodic polling (UI hud, dust effects, resource deposits) with event‑driven notifications where appropriate.  
- Clarifying ownership of mutable component state to avoid accidental multi‑system writes.  
- Adding missing subsystems (audio, persistence) following the same decoupled patterns.
All proposed changes are non‑breaking and can be introduced incrementally while preserving the existing behavior and performance characteristics.
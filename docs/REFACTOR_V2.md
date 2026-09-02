# SFML3 Refactoring Plan v2 — Corrected (Reality-Checked)

> **Generated:** 2026-09-02
> **Authoritative source:** This document is derived from a full repository audit (269 files, 14 subsystems) and was **re-verified against the actual current code** before writing. The original v2 draft (pre-verification) contained several items that are already done or based on files that no longer exist; it has been corrected here.
> **Current state:** 52 entities, clean build, all validators passing.

## How this plan was built

Every item below was **verified against the live source** rather than taken from the audit's exploratory notes. Several headline findings from the initial audit were **stale** and are explicitly retired here:

| Retired item | Why it is retired |
|--------------|-------------------|
| "`WorldUiRenderer` reads EntityRegistry directly" | Already fixed — `draw(target, const WorldUiViewModel&)` consumes the view model only (WorldUiRenderer.cpp). |
| "`BaseEntity` god aggregate, 23 accessors" | `BaseEntity` is **fully removed** (no file, zero references). ComponentRegistry is the sole owner. |
| "Split GameManager into GameLoader + GamePresenter" | Already done — `GameManager` is a thin coordinator owning `GameLoader` + `GamePresenter` + `WorldInteractionController`. |
| "Data-drive `WorldUiInteraction` EntityKind branches" | Already data-driven — it uses `EntityUiProfile` (`entityUiProfile(selected->kind)`). |
| "Add EntityKind index to EntityRegistry" | Decided *leave* (AGENTS Phase 9 item 7): `findFirstId`/`remove` are O(N) but only at bootstrap/rare paths; not worth an index at 52 entities. |
| "ComponentRegistry 596 lines of boilerplate → templates" | Debatable trade-off — AGENTS documents explicit accessors as intentional for clarity. Not recommended. |

---

## Verified Open Work (only what is actually left)

| # | Item | Severity | Risk | Effort | Verified |
|---|------|----------|------|--------|----------|
| **A1** | Split `NavigationAgentComponent` (336-line fat component) | Medium | Medium | 2 days | Reviewed → **HIGH-CHURN, leave as-is** (see §A1) |
| **A2** | Remove hardcoded kinds from `VisualFeedbackSystem` (`isTree`/`isGoldStone`) | Low | Low | 0.5 day | Yes — lines 16-31 |
| **A3** | Split `LdtkWorldLoader.cpp` (1021 lines) | Low | Low | 1-2 days | Yes — single large parser |
| **A4** | Add real unit tests (current `tests/` dir is empty) | Medium | Low | ongoing | Yes — empty dir |
| ~~A5~~ | ~~Clean dead `<iostream>` includes~~ | ~~Low~~ | ~~Low~~ | ~~0.5 day~~ | **CANCELLED after verification** — all 14 `<iostream>` includes are actually used (`std::cout`/`std::cerr` `[LDtk]`/`[GameManager]`/`[validate]` log output; user deferred debug-output removal, AGENTS: "do not touch"). |
| **A6** | Revisit `REFACTOR_PLAN.MD` / docs overlap | Low | Low | 0.5 day | Yes — 9 docs overlap |

Each item is described in detail below.

---

### A1 — Split `NavigationAgentComponent` → **REVIEWED: HIGH-CHURN — leave as-is**

**Severity:** Medium · **Risk:** Medium · **Effort:** 2 days originally · **Status:** Analysed, recommended **DO NOT split** (unless navigation becomes a profiled hotspot)

- **Problem:** `src/Entity/NavigationAgentComponent.hpp` is 336 lines and mixes four concerns: (A) destination/waypoints/path state, (B) rejected destinations + retry, (C) ramp congestion overrides, (D) ramp route/traversal state.
- **Verified:** 336 lines. Full consumer audit performed across all 10 touch points (`NavigationSystem`, `ResourceOrderAcquirer`, `WorkerOrderExecutor`, `WorkerOrderState`, `PawnWorkSystem`, `ResourceTargetQuery`, `EntityFactory`, `ComponentRegistry`, `EntityAssemblyCatalog`, `ResourceAssignmentState.hpp`).
- **Why NOT to split (the honest finding):**
  - **High-churn, interleaved consumer.** `NavigationSystem.cpp` (the dominant consumer, 1210 lines) touches all four groups; its core functions — `continueRampTransition`, `validateRampRouteCandidate`, `planRampApproach`, `planDirectDestinationOrChooseDetour`, `selectRampRoute`, `prepareDestination` — interleave Groups **A+C+D** inside single conditional chains. Each would need ≥3 component references threaded through.
  - **Whole-aggregate value copies.** `ResourceOrderAcquirer` copies/moves the *entire struct* (`NavigationAgentComponent qualifiedAgent = std::move(validation->probeAgent)`) and `ResourceAssignmentState.hpp` stores `NavigationAgentComponent probeAgent` by value. A split forces a composite snapshot struct or multi-component orchestration.
  - **Composite clear methods.** `clear()`/`clearRoute()`/`clearDestination()` cross all groups and are called from 6 files; every caller would change.
  - `ComponentRegistry` would need parallel maps + get/set/erase triplets per new component (mechanical but voluminous).
- **Verdict:** matches the existing "decided: leave" stance on the EntityKind index and explicit ComponentRegistry accessors — low payoff at 52 entities, high regression risk in the ramp subsystem (AGENTS: ramps are the highest-risk subsystem; any ramp-render/logic edit needs manual checks). Groups B (2 fields) and C (2 fields) are too small to justify extraction.
- **When to revisit:** only after profiling shows navigation is a real frame hotspot, or when per-agent state grows (e.g., new route/retry policies). Use the low-churn boundary if ever attempted: **Group A `PathFollower`** + **Group D `RampRouteState`** (merge C into D), leaving B+scalar timers together.
- **Gate if attempted:** must not change a single A*/ramp behavior; run `--validate-map`, `--validate-gameplay`, `--validate-animations`; manually verify ramp entry/exit both directions.

---

### A2 — Remove hardcoded kinds from `VisualFeedbackSystem` ✓ DONE

**Severity:** Low · **Risk:** Low · **Effort:** 0.5 day · **Status:** Complete (all validators green, 0 warnings/errors)

- **Problem:** `src/Presentation/VisualFeedbackSystem.cpp:16-31` hardcodes `isTree(kind)` / `isGoldStone(kind)` and switches on `EntityKind::Sheep` (line 145). New resource types require editing this presentation system — an OCP smell.
- **Verified:** lines 16-31 (isTree/isGoldStone) and the 141-149 switch confirmed.
- **Action (done):** added `src/Presentation/HitReactionCatalog.{hpp,cpp}` following the existing `ResourceVisualCatalog` lookup idiom — a public `HitReactionStyle` enum and `hitReactionStyleForKind(EntityKind) -> std::optional<HitReactionStyle>`. `VisualFeedbackSystem::consume` now calls the catalog; the hardcoded `isTree`/`isGoldStone`/`Sheep` checks are removed. New files registered in `SFML3.vcxproj` / `.filters`.
- **Gate:** preserve the exact current effects for tree (sway), sheep bounce, gold impact. **Verified:** build succeeded (0 warnings/errors); `--validate-map` (Entities=52), `--validate-gameplay` ("passed"), `--validate-animations` (clips=38), `git diff --check` clean.

---

### A3 — Split `LdtkWorldLoader.cpp`

**Severity:** Low · **Risk:** Low · **Effort:** 1-2 days

- **Problem:** `src/Map/LdtkWorldLoader.cpp` is 1021 lines: LDtk JSON parsing, geometry computation, spawn inference, and ramp geometry all in one unit. Hard to test and navigate.
- **Verified:** 1021 lines confirmed.
- **Action (candidate split):** separate terrain/IntGrid parsing, entity definitions + instances, ramp geometry, and render-data parsing into focused helpers while keeping `LdtkWorldLoader` as the public entry point over `AuthoredWorldDto`.
- **Gate:** `--validate-map` (loads the real `Assets/map.ldtk`) must produce identical output (Entities=52, tiles=985).

---

### A4 — Add real unit tests

**Severity:** Medium · **Risk:** Low · **Effort:** ongoing

- **Problem:** the repository has headless characterization tests (`src/Validation/GameplayValidation.cpp`, 6 functions run via `--validate-gameplay`) but **no unit tests**; the `tests/` directory exists and is **empty**.
- **Verified:** `tests/` empty; validators exist elsewhere.
- **Action:** add a focused test target (or extend `--validate-gameplay`) covering, in priority order:
  1. `AStarPathfinder` — budgeting, unreachable termination, resume.
  2. `ResourceAssignmentState` — fair queue, reservation, release.
  3. `ResourceHarvestSystem` — overlap validation, depletion, the **double-award** path AGENTS warns about.
  4. `CollisionBodyAdapter::remove` — lockstep teardown.
- **Note:** decide whether `tests/` hosts a real test target or whether characterization tests stay in `--validate-gameplay`. Do not start a full framework (`AGENTS`: no new framework merely to look abstract) unless a real unit-test need appears — the current `--validate-gameplay` already provides regression coverage for the highest-value areas.

---

### A5 — Clean dead includes / remnants

**Severity:** Low · **Risk:** Low · **Effort:** 0.5 day

- **Action:** sweep for now-unused `<iostream>` (Phase 9 item 8 removed the prints — confirm includes were not left behind in `ActionSystem.cpp`/`BuildingSystem.cpp`) and other dead includes surfaced by the audit.
- **Gate:** build + `git diff --check`.

---

### A6 — Reconcile documentation overlap

**Severity:** Low · **Risk:** Low · **Effort:** 0.5 day

- **Problem:** 9+ docs overlap (`AGENTS.md`, `REFACTOR_PLAN.MD`, `CODEBASE_REFACTOR_MASTER_PLAN.md`, `GAMEPLAY_REFACTOR_MAP.md`, `LDTK_RUNTIME_WORLD_REFACTOR_PLAN.md`, `DYNAMIC_MULTI_LEVEL_PATHFINDING_REFACTOR_PLAN.md`, `REFACTORING_PLAN.md`, `REFACTOR_V2.md`, `UI_ARCHITECTURE.md`, `ECS_AND_PATTERN_DECISION.md`). Several progress counts are stale.
- **Action:** keep `REFACTOR_PLAN.MD` as the canonical status tracker (it already hosts the Phase 0/9 status tables) and mark this `REFACTOR_V2.md` as the *current* verified work plan; cross-reference instead of duplicating.

---

## Deliberately deferred (do not do now)

| Item | Reason |
|------|--------|
| **Spatial hash broad phase in CollisionWorld** | No measured stall at 52 entities. `AGENTS`: "Diagnose frame stalls with counts/timings before swapping algorithms." Revisit only when profiling shows collision > ~2 ms/frame or entity count grows well past 100. |
| **External catalog data (JSON/msgpack)** | No designer/tooling/hot-reload need exists; in-code immutable catalogs are already validated at startup (`--validate-animations`). An external format only adds a parse layer and failure surface. |
| **Full ECS migration** | `ECS_AND_PATTERN_DECISION.md`: defer until profiling triggers. ComponentRegistry access is intentional. |
| **Template-based ComponentRegistry accessors** | AGENTS documents explicit per-component accessors as intentional for clarity; no measured benefit. |

---

## Suggested execution order

```
A5 (fast cleanup) → A2 (fast, low risk) → A1 (navigation split, verify carefully)
       ↓                                            ↓
                                                A3 (parser split)
       ↓
A4 (tests — tie to A1/A3 work)   A6 (docs, ongoing)
```

- **A2 and A5** are fast, low-risk wins you can land first with all validators green.
- **A1** is the only medium-risk item — do it before A4 so tests cover the new split components, and verify no A*/ramp behavior changes.
- **A3** after A1 so the parser split doesn't conflate with component-split change review.

## Validation gate (run after every item)

```powershell
rtk cmd /c validate.bat
rtk .\x64\Debug\SFML3.exe --validate-map
rtk .\x64\Debug\SFML3.exe --validate-animations
rtk .\x64\Debug\SFML3.exe --validate-gameplay
rtk git diff --check
```

Expected current baselines: map `Entities=52`, `--validate-map` "All checks passed", `--validate-gameplay` green.

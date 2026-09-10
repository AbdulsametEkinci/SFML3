# Audio System Refactor — Event-Driven Cues + Priority Voice Management

Status: **Implemented (phases 1-6) — tuning pending at runtime**

This document captures the refactor plan for the presentation audio
subsystem. It replaces the current "frame-state polling" model (timer
crossing derived inside `AudioSystem`) with an event-driven cue model plus a
priority/budget-based voice manager, so the system scales cleanly to
many Pawns + Hero + enemies without hearing-priority and voice-stealing
problems.

---

## 1. Why are we doing this?

The current architecture is sound (Gameplay → Presentation separation is
good). The pain points are concentrated in how **cadence audio** is produced:

| Concern | Current behavior | Problem |
|---------|------------------|---------|
| Footstep | `Snapshop → collectFootsteps() → motionElapsed % 0.3s == footstep` | The *"foot touched the ground"* fact is not produced by gameplay/animation; `AudioSystem` **guesses** it from a hard-coded 0.3s stride. |
| Work strike | `workerElapsed` wrap == chop/mine sound | Same: the *impact moment* of the gather animation is approximated from a timer wrap. |
| `GamePresenter::collectX()` | `collectFootsteps()`, `collectWorkStrikes()`, `collectSwingAttacks()` | Grows into `collectHarvest/collectHit/collectDeath/...`; the presenter starts to know gameplay details. |
| Voice allocation | per-`sourceId` hard-owned slot per pool | Solves "same source must not overlap itself", but does **not** solve "40 pawns → which sounds matter most?" That is a global prioritization problem, not a source-management problem. |

We keep the things that already work:

- `IntentBuffer → Simulation → GameplayEventBuffer → WorldSnapshot → Presentation`
- Separate swing / footstep / work / impact voice pools (worker horde must not
  steal an attacker's swing voice).
- `GameplayEventPublisher` fan-out to presentation subscribers.
- Unit-only TakeDamage sound — melee harm thunks at the swing impact moment
  (`AttackImpactEvent`), work-struck sheep on their harvest `EntityDamagedEvent`;
  trees/gold/bushes stay silent because their own work strike already announces
  the blow.

---

## 2. Target architecture

```text
                        SIMULATION
                             │
          ┌──────────────────┴─────────────────┐
          │                                    │
       State                              Gameplay Events
          │                                    │
          │                         ┌──────────┼──────────┐
          │                         │          │          │
          │                    DamageEvent  WorkHit    Defeated
          │
          ↓
       Snapshot
          │
          ↓
                      PRESENTATION
          │
     ┌────┼───────────────┐
     │    │               │
  Render VFX            Audio
                         │
                  ┌──────┼───────┐
                  │      │       │
              Cues / Requests    │
                  │      │       │
                  └──────┼───────┘
                         ↓
                  Voice Manager
                         ↓
                  Priority × Distance × Budget
                         ↓
                     Actual SFX
```

### The three concepts (locked vocabulary)

- **Event** = "this happened" (authoritative, may be shared by VFX/UI/gameplay).
- **Cue** = "I suggest playing this sound" (audio-domain hint, not a promise).
- **AudioRequest** = the actual internal request the `VoiceManager` consumes.

A `Cue` never means *"the sound will definitely play"*. It means *"this
sound is a candidate."* `VoiceManager` decides whether it actually plays,
based on priority, distance, budget, existing voices, and stealing rules.

---

## 3. Cue producers and consumers

| Cue | Producer (locked) | Payload | Consumer |
|-----|-------------------|---------|----------|
| `FootstepCue` | **Animation cue owner** — a footstep marker inside the walk animation cycle (`AnimationEventSystem` / `AnimationPlayback` cue mechanism). Owner must be a single place; `EntityStateSystem` stays a timer updater, it is **not** the cue owner. | `{ entityId, position, surfaceType }` | `AudioSystem::handleFootstepCue()` → `playFootstep` (distance gain, pitch jitter) |
| `WorkImpactCue` | **Interim:** `ResourceHarvestSystem` when a resource actually takes damage. **Target (final):** the gather-animation impact marker; the `EntityDamagedEvent`/`ResourceHitEvent` (gameplay) and the SFX impact moment may diverge. | `{ workerId, resourceType, position }` | `AudioSystem::handleWorkImpactCue()` → `playChop` / `playMine` |
| `SwingCue` (a.k.a. `AttackStartedCue`) | `ActionSystem::startAttack()` the moment `ActionState` flips to `Attacking`. This is a clean state-change consequence. (`SwingCue` is consistent with the existing `SwingInput` vocabulary.) | `{ attackerId, weaponKind, variant }` | `AudioSystem::handleSwingCue()` → `playSwing` |
| `ImpactCue` (TakeDamage) | Melee: swing impact moment `AttackImpactEvent` (fires at the attack profile's authored `impactFraction`), so the harm thunk lands with the knockback push mid-swing. Work-struck sheep: `EntityDamagedEvent` (butcher loop, no attack impact). | `{ targetId, damage }` | `AudioSystem::handleImpact()` → `playTakeDamage` (only `isUnitKind`); `AudioSystem::handleDamaged()` → `playTakeDamage` (only `EntityKind::Sheep`) |
| `DeathCue` (optional) | Not built yet. Keep `EntityDefeatedEvent → AudioSystem` direct. Only introduce a `DeathCue` if later we need presentation-specific timing (death variant, faction, corpse type, etc.). | `{ targetId, ... }` | `AudioSystem::handleDefeated()` → `playDeath` (only `isUnitKind`) |

> Keep domain semantics honest:
> `ResourceHitEvent / EntityDamagedEvent` (gameplay fact: resource amount
> decreased / unit took damage) is **not** the same as
> `WorkImpactCue` (SFX moment: the tool made contact). Do not fuse them into
> one event.

---

## 4. AudioRequestBuffer (frame-local, not a queue)

Rename/think of the request store as a **frame-local transient batch**, not a
long-lived queue:

```text
Frame N
   requests  (produced this frame only)
      ↓
   resolve   (score + budget + steal)
      ↓
   play      (voices)
      ↓
   discard   (end of frame)
```

```cpp
// AudioSystem (internal)
std::vector<AudioRequest> m_requests; // reset() at the start of each update()
```

An `AudioRequest` carries what the voice manager needs:

```cpp
struct AudioRequest {
    AudioCategory category; // Footstep | WorkImpact | Swing | Impact | Death | UI
    std::uint32_t sourceId;
    sf::Vector2f  position;   // for distance
    float         basePriority;
    int           clipIndex;  // resolved clip selector (or variant + kind)
    float         volumeGain; // 0..1, multiplied from distance
};
```

---

## 5. VoiceManager — selection algorithm

Decision locked: a **single final score**, not a multi-key sort.

```text
finalScore  = basePriority * distanceGain
distanceGain = clamp(1 - distance / maxDistance(category), 0, 1)
```

Sort order (deterministic):

1. `finalScore` descending
2. `distance` ascending (nearer wins ties)
3. `sourceId` ascending (stable, deterministic tie-break)

Then take the **top N** where N = active voice budget (see below).

*Implemented:* score, per-category budgets, per-(source, category)
cooldown, frame-local batch, and the greedy preferred/idle/steal slot
allocation below. `VoiceManager::resolveSelection(listener)` returns a
`Selection` (`vector<SlotPlay> play` + `vector<SlotStop> stop`); the stops
execute before the plays.

### Voice ownership: soft "preferred" voice, not hard ownership

**Implemented.** The per-category voice grids are *slots*, not hard per-source
pools. Each slot keeps a lease (`sourceId`, `clipSeconds`, `startedAt`, `score`)
that survives across frames, so a still-ringing tail can be handed to a better
newcomer. Allocation is greedy, best-first, over the per-category budget:

- If the source already owns a slot this frame, skip (multi-slot protection).
- **Preferred reuse:** reuse the source's own slot; while it still rings within
  the first `restartFraction = 0.6` of its clip the re-trigger is swallowed (no
  self-overlap, no truncated whoosh).
- **Idle slot:** otherwise claim the first free slot (not ringing, not already
  reallocated this frame).
- **Steal:** otherwise compare against the currently ringing slot with the
  lowest lease score; a strictly better newcomer (higher score) steals it —
  the old owner's slot stops first (`Selection.stop`), then the newcomer plays.

This keeps the "same source doesn't overlap itself" benefit while letting the
budget reallocate under load (Hero vs. 15 pawns).

---

## 6. Priorities, budgets, and spam policy (starting values, to tune)

### Priority table

| Category | basePriority | maxDistance (px) |
|----------|--------------|------------------|
| Swing (own attacker) | 120 | 800 |
| Impact / TakeDamage | 110 | 800 |
| WorkImpact (chop / mine) | 100 | 600 |
| Footstep (near, fast walker) | 60–80 (by speed) | 500 |
| UI / Ambient | 20–40 | 500 |

### Voice budget

Start **~20–24 actual simultaneous voices** (per-frame top-N), not 32–48:

```text
Swing                   6
Impact                 4
Death                   2
Work                    5
Footstep                5
UI                      2
```

All budget numbers are **tuning placeholders** — set by play-testing.

### Spam / cooldown policy (per source + category)

New requests are suppressed if `now - lastRequest(sourceId, category)`
is below a minimum interval. This protects against badly imported or
too-fast animations, and it caps request volume regardless of pawn count.

| Category | min interval (start) |
|----------|----------------------|
| Footstep | 120 ms |
| WorkImpact | 300 ms |
| Swing | 150 ms |
| Impact | 200 ms |

Implementation note: keep a small `std::unordered_map<(sourceId, category), float lastTime>`; clear entries for sources that no longer exist each resize/session.

---

## 7. Per-frame flow

1. Simulation runs (unchanged); it produces gameplay state + `GameplayEventBuffer`.
2. `GamePresenter::update()`:
   - `publishEvents(...)` — unchanged.
   - `rebuild(session)` — builds the immutable snapshot (animation clocks, positions) as today.
   - **New:** presentation cue producers push `AudioRequest`s into
     `AudioSystem`'s frame-local `m_requests` buffer (either via
     `GameplayEventPublisher` signals or a narrower `AudioSystem::submitCue(...)`).
3. `AudioSystem::update(...)`:
   - `VoiceManager::resolveSelection(listener)` scores, sorts, and allocates
     slots (preferred reuse with restart guard, idle pick-up, lowest-score
     steal).
   - Execute the returned `Selection`: `AudioPlayer::stopSlot` for stolen
     voices, then `AudioPlayer::playSlot` per winner with
     `volumeGain = request.volumeGain * distanceGain`.
4. Rendering / VFX / UI consume the same snapshot and events as today.

---

## 8. Files affected

| File | Change |
|------|--------|
| `src/Event/Signal.hpp` | Unchanged (already the pub/sub primitive). |
| `src/Presentation/GameplayEventPublisher.hpp` | Add typed routes/signals for cues that travel through the publisher. Decide **one unified `GameplayEvent` variant vs. separate signals on architectural simplicity, not on performance** — the cue volume is tiny at this scale; stay consistent with the existing publisher. |
| `src/Audio/AudioRequest.hpp` (new) | `AudioCategory`, `AudioRequest`. |
| `src/Audio/VoiceManager.hpp/.cpp` (new) | Score/budget/steal logic, preferred-voice map, cooldown ledger. |
| `src/Audio/AudioPlayer.hpp/.cpp` | Keep clip loading + voice pools (swing/footstep/work/impact). `play*()` methods become `VoiceManager`-driven; remove hard per-source ownership. |
| `src/Audio/AudioSystem.hpp/.cpp` | Replace `collect*` timer-crossing logic with cue intake + `VoiceManager` orchestration; keep `handleDamaged`/`handleDefeated` event handlers; add `handleFootstepCue`, `handleWorkImpactCue`, `handleSwingCue`. Remove `m_footstepStrideBySource`, `m_strikeElapsedBySource`, `m_swingPlayingBySource`. |
| `src/Core/GamePresenter.hpp/.cpp` | Remove `collectFootsteps()`, `collectWorkStrikes()`, `collectSwingAttacks()`. Presenter returns to pure orchestration (snapshot → publish → draw). Swing `SwingInput` may migrate to `SwingCue`. |
| `src/Entity/AnimationPlayback*` / *new* `AnimationEventSystem` | Footstep marker → `FootstepCue` (single owner, locked). |
| `src/Gameplay/ResourceHarvestSystem.hpp/.cpp` | Emit `WorkImpactCue` at resource-hit timing (interim location). |
| `src/Gameplay/ActionSystem.hpp/.cpp` | Emit `SwingCue` inside `startAttack()` right after the state flip. |
| `src/Gameplay/DefeatedSystem.hpp/.cpp` | (Optional later) `DeathCue` only if presentation-specific timing is needed. Until then `EntityDefeatedEvent → AudioSystem` directly. |

---

## 9. Implementation status

All phases are implemented and pass build + `--validate-gameplay` + a short
runtime probe. Remaining work is runtime tuning of the placeholder numbers
(budgets, intervals, max distances).

1. **Model layer:** `AudioCategory` + `AudioRequest` (with `clipSeconds` for
   slot ring tracking) + `VoiceManager`
   (score/budget/cooldown/soft-preferred-steal) — DONE, wired in.
2. **Swing adoption:** `ActionSystem::startAttack()` emits `SwingCue`;
   publisher routes it; `AudioSystem` submits it to the `VoiceManager`. The
   presenter's swing edge sampling is gone — DONE.
3. **Footstep adoption:** the walk clock owner (`Animation::Playback`) latches
   each foot-strike; `EntityStateSystem` drains it into `FootstepCue`;
   `AudioSystem` replaces stride-crossing. The `collect*` sampling path is
   deleted — DONE.
4. **Work strike adoption:** `ResourceHarvestSystem` emits `WorkImpactCue` at
   the resource-hit moment (documented interim owner); timer-wrap polling is
   gone — DONE.
5. **Voice budget + soft allocation:** global top-N selection, per-category
   budgets, per-source/category cooldown, distance gain, and the greedy
   preferred → idle → steal slot allocation — DONE. `AudioPlayer` executes the
   `VoiceManager`'s stop/play commands on its slot-addressed voices; only the
   take-damage thunk keeps a dedicated per-source pool (plays straight to the
   player, outside the budget).
6. **Cleanup:** dead `collect*` methods and timer maps removed; presenter is
   pure orchestration — DONE.

Validation each phase:
- `MSBuild.exe SFML3.sln /t:Build /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo`
- `.\x64\Debug\SFML3.exe --validate-gameplay`
- 5s runtime probe + `git checkout -- Assets/map.ldtk`

---

## 10. Explicitly non-negotiable (keep as-is)

- Gameplay never reads presentation state; snapshot stays immutable.
- Separate pools per audio family (swing / footstep / work / impact).
- TakeDamage only for `isUnitKind` targets (trees/gold/bushes silent).
- Events for transient facts, cues for audio suggestions, snapshot for
  persistent state — three distinct tools, not one.

---

## 11. Decisions before coding (resolved, as implemented)

- **Cue transport:** reuse the existing `GameplayEventPublisher` pub/sub with
  dedicated typed signals per cue type (`subscribeSwing`, `subscribeWorkImpact`,
  `subscribeFootstep`). No second transport or separate event pipeline — the
  cue structs join the `GameplayEvent` variant and the publisher routes them to
  their own signals, consistent with `TargetDamageFeedback`.
- **`SwingCue` naming:** kept for consistency with existing `SwingInput`;
  semantically the cue means "the attack swing began".
- **FootstepCue ownership:** produced by the animation clock owner
  (`Animation::Playback` latch drained by `EntityStateSystem`). Audio never
  infers steps from raw `motionElapsed`/velocity thresholds. v0 uses the shared
  run-clip cadence (0.3s) at the animation owner, not per-sprite-frame markers.
- **WorkImpactCue ownership:** v0 in `ResourceHarvestSystem` at the
  resource-hit moment; documented as the interim owner. A later animation-cue
  pass may move it to the actual work-impact frame.
- **ImpactCue / damage audio:** melee take-damage thunk plays at the swing
  impact moment (`AttackImpactEvent`, mid-swing at the profile's authored
  `impactFraction`) straight to `AudioPlayer`, not through the budget; the
  work-struck sheep keeps its thunk on the authoritative `EntityDamagedEvent`.
- **DeathCue:** deferred. `EntityDefeatedEvent → AudioSystem` directly if and
  when death audio arrives.
- **Audio request lifetime:** `AudioRequestBuffer` is a frame-local batch
  (`VoiceManager::beginFrame()`), not a persistent FIFO queue.
- **Voice allocation:** globally constrained by priority + budget; slots are
  soft-preferred per source with idle pick-up and lowest-score stealing, so the
  same source never overlaps itself but a horde can take a ring-tail from a
  lower-ranked owner. The take-damage thunk plays outside this budget on its
  dedicated per-source pool (see §11 ImpactCue).
- **Priority model:** `finalScore = basePriority × distanceGain`; `sourceId`
  is only a deterministic tie-breaker. Implemented as the primary sort key.
- **Budgets / cooldown / distance values:** provisional tuning parameters,
  to be validated on the first playable runtime test.
# Pawn work cleanup

## Boundaries

- Intent: ID-addressed request for this frame. Orders: persistent jobs. Events/cues: confirmed results and presentation feedback.
- Inventory owns resource type, amount and capacity; only successful collection replaces its contents.
- Work policy derives delivery eligibility from job and cargo. Do not cache that decision in worker flags.
- WorkCycle owns interaction time, impact and completion. Explicit commands cancel immediately; automatic transitions finish the active swing.
- Order transitions own order replacement, reservation release, pending acquisition removal and navigation cancellation. Idle waiting does not reset retry timers.
- Target acquisition chooses work; approach/navigation reaches it; gather/build/deliver apply their own outcomes.
- Rendering consumes snapshots. Audio resolves a specific clip and its duration together before voice allocation.

## Deferred feature — partial delivery when resources run out

Requested by the user; implement AFTER this cleanup, not as part of it:

1. A resource worker finishes the current swing.
2. A completed target search reports no suitable resource.
3. If cargo is nonempty, deliver the partial load to Castle.
4. Keep the selected resource job and periodically search again after delivery.
5. A respawned/reset resource becomes eligible through normal acquisition.

Injection point: the work-policy response to a completed acquisition result
(`NoWorkAvailable`), never inventory.collect(), rendering or audio. A pending
path search is not evidence that resources ran out. User job changes remain
immediately interruptible and preserve cargo until actual collection/deposit.

## Preserved behavior

- Full wood -> Castle; choose Butcher -> sheep; choose Lumberjack before collection -> Castle.
- Builder interrupts delivery without modifying cargo; new placement takes priority;
  idle builders resume unfinished buildings.
- Resource damage/collection happens at impact; target removal cannot truncate the worker's swing.
- No work means idle with a retry deadline, not loss of job or inventory.
- Partial cargo stays in inventory until the deferred feature above is implemented.

## Implemented ownership

| Owner | Responsibility |
| --- | --- |
| PawnJobSystem / BuildingPlacementSystem | Accept ID-addressed user commands; request explicit order transitions |
| PawnWorkPolicy | Derive full matching-cargo delivery and collection eligibility without cached flags |
| PawnWorkSystem / WorkerAcquisitionQueue | Schedule one discovery per frame across all jobs, preserve retry deadlines |
| ResourceOrderAcquirer | Resource shortlist, route qualification and reservation commit |
| BuildingWorkQueries | Read-only unfinished-building / Castle eligibility and nearest-target selection |
| WorkerOrderTransitions | End/replace orders, cancel route jobs, release reservations and queued searches; preserve automatic swing tails and committed ramp exits |
| WorkerApproach / WorkerInteractionQueries | Shared target geometry, movement and ramp-aware idle settling; no stockpile or inventory dependency |
| WorkCycle | Interaction/recovery clock, single impact marker, explicit cancel and automatic finish; unused cycle time carried to the next advance |
| GatherOrderExecutor | Produce ResourceHitIntent at the cycle's impact |
| ConstructionOrderExecutor | Advance building work and emit hammer/completion feedback |
| DeliveryOrderExecutor | Transfer cargo at Castle and emit ResourceDepositedEvent |
| ResourceHarvestSystem | Validate hits, change resource health/cargo, notify target loss through transitions |
| WorldSnapshotBuilder / renderer | Publish/read work phase and elapsed time; no animation callback drives gameplay |
| AudioSystem / AudioPlayer / VoiceManager | Resolve a fixed clip index with its duration, admit requests, play the same resolved clip |

Audio cyclic variation advances when a request is resolved, including requests
subsequently rejected by distance/voice admission. Hammer restart protection is
cue-specific, so a previous clip's tail does not impose an extra swing delay.

Legacy instant BuildingSystem/BuildIntent/Space input was removed. Existing
validation call sites were migrated to the new queue and policy API; no new tests
were added or run. Debug x64 compilation succeeded. Interactive gameplay review
is left to the user.

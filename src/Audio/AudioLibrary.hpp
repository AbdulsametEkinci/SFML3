#pragma once

#include "AudioCue.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"

namespace Audio
{
// Presentation-side mapper from gameplay types to AudioCueId. This is the
// ONLY place EntityKind/PawnJob touch audio: the cue catalog stays gameplay-
// agnostic, so adding a new unit type or job never edits the asset tables.
//
// All three Attack/ clips exist and the animator's variant drives the whoosh:
// Hero and Warrior alternate Sword Attack 1 / 2 (their attack variants are
// 0/1), the Lancer always uses the heaviest clip (Sword Attack 3). The variant
// maps to the Swing cue's Indexed clip slot (0/1/2).
[[nodiscard]] int swingClipVariantIndex(EntityKind kind, int variant);

// Which cue a worker's strike plays, keyed by the pawn job (the same job that
// picks the worker animation). Only Lumberjack (wood chop) and Miner (mine)
// have cue-backed strike sounds; butchering sheep stays silent (returns
// AudioCueId::Count).
[[nodiscard]] AudioCueId workCueForJob(PawnJob job);
}
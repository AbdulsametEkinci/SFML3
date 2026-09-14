#pragma once

#include "AudioCue.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"

namespace Gameplay
{
enum class AttackImpactDelivery;
}

namespace Audio
{
// Presentation-side mapper from gameplay types to AudioCueId. This is the
// ONLY place EntityKind/PawnJob touch audio: the cue catalog stays gameplay-
// agnostic, so adding a new unit type or job never edits the asset tables.
//
// All three Sword Attack clips exist and the animator's variant drives them:
// Hero and Warrior alternate Sword Attack 1 / 2 (their attack variants are
// 0/1), the Lancer always uses the heaviest clip (Sword Attack 3). The variant
// maps to the SwordSwing cue's Indexed clip slot (0/1/2). Archer maps to the
// cyclic BowSwing cue, whose two clips do not require visual variants.
[[nodiscard]] AudioCueId swingCueFor(EntityKind kind);
[[nodiscard]] int swingClipVariantIndex(EntityKind kind, int variant);
[[nodiscard]] AudioCueId blockedCueFor(EntityKind kind);

// Which cue a worker's strike plays, keyed by the pawn job (the same job that
// picks the worker animation). Only Lumberjack (wood chop) and Miner (mine)
// have cue-backed strike sounds; butchering sheep stays silent (returns
// AudioCueId::Count).
[[nodiscard]] AudioCueId workCueForJob(PawnJob job);

// Combat result -> authored impact family. Direct attacks use Sword assets;
// projectile attacks use Bow assets. Lethal and non-lethal reactions remain
// separate cues so the caller submits exactly one sound per resolved hit.
[[nodiscard]] AudioCueId takeDamageCueFor(
    Gameplay::AttackImpactDelivery delivery);
[[nodiscard]] AudioCueId deathCueFor(
    Gameplay::AttackImpactDelivery delivery);
}

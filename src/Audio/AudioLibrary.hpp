#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"

namespace Audio
{
// Data-driven home for "which sound does this attack swing use" decisions - a
// seed of a larger audio library (clip sets + pitch/volume per kind). Maps an
// attacker kind + animation variant to a swing clip index into the Attack/
// set: 0 = "Sword Attack 1", 1 = "Sword Attack 2", 2 = "Sword Attack 3".
//
// Hero and Warrior alternate Sword Attack 1 / 2 (their attack variants are
// 0/1). The Lancer always uses the heaviest clip (Sword Attack 3). Special
// cases live here - NOT spread across gameplay, the event source, or the
// player.
[[nodiscard]] int swingClipIndex(EntityKind kind, int variant);

// Which impact clip family a worker's strike plays, keyed by the pawn job
// (the same job that picks the worker animation). Only Lumberjack (wood chop)
// and Miner (mine) have clip sets; butchering sheep stays silent.
enum class WorkSound
{
    None,
    Chop,
    Mine,
};

[[nodiscard]] WorkSound workSoundForJob(PawnJob job);
}
#include "AudioLibrary.hpp"

namespace Audio
{
int swingClipVariantIndex(EntityKind kind, int variant)
{
    switch (kind)
    {
    // The Lancer's swing reads better on the heaviest clip (Sword Attack 3).
    case EntityKind::Lancer:
        return 2;
    // Hero and Warrior alternate Sword Attack 1 / 2 (both have attack
    // variantCount = 2).
    default:
        return variant > 0 ? 1 : 0;
    }
}

AudioCueId workCueForJob(PawnJob job)
{
    switch (job)
    {
    case PawnJob::Lumberjack:
        return AudioCueId::WoodChop;
    case PawnJob::Miner:
        return AudioCueId::MineStrike;
    case PawnJob::Builder:
        return AudioCueId::BuildStrike;
    default:
        return AudioCueId::Count;
    }
}
}

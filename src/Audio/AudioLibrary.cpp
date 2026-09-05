#include "AudioLibrary.hpp"

namespace Audio
{
int swingClipIndex(EntityKind kind, int variant)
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

WorkSound workSoundForJob(PawnJob job)
{
    switch (job)
    {
    case PawnJob::Lumberjack:
        return WorkSound::Chop;
    case PawnJob::Miner:
        return WorkSound::Mine;
    default:
        return WorkSound::None;
    }
}
}
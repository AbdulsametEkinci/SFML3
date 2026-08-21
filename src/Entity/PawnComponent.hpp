#pragma once

enum class PawnJob
{
    Unassigned,
    Builder,
    Lumberjack,
    Butcher,
    Miner,
};

struct PawnComponent
{
    PawnJob job = PawnJob::Unassigned;
};

#include "EntityUiProfile.hpp"

namespace
{
const UI::EntityUiProfile noWorldUi;

const UI::EntityUiProfile heroWorldUi{
    {},
    {
        {
            UI::SkinId::SmallBarBase,
            UI::SkinId::SmallBarFill,
            // Hero runtime visual pivot (96, 128) -> local anchor (96, 40).
            {{0.0f, -88.0f}, {0.5f, 0.5f}, 0.8f},
            2,
            {59.0f, 0.0f},
            138.0f,
        },
    },
};

const UI::EntityUiProfile castleWorldUi{
    {},
    {
        {
            UI::SkinId::BigBarBase,
            UI::SkinId::BigBarFill,
            {{0.0f, -176.0f}, {0.5f, 0.5f}, 0.8f},
            3,
            {51.0f, 0.0f},
            218.0f,
        },
    },
    UI::WorldPlacementCursorElementProfile{
        UI::SkinId::Cursor04,
        {{
            {-160.0f, -32.0f},
            {128.0f, -32.0f},
            {-160.0f, 64.0f},
            {128.0f, 64.0f},
        }},
    },
};

const UI::EntityUiProfile barrackWorldUi{
    {},
    {
        {
            UI::SkinId::BigBarBase,
            UI::SkinId::BigBarFill,
            {{0.0f, -176.0f}, {0.5f, 0.5f}, 0.8f},
            3,
            {51.0f, 0.0f},
            218.0f,
        },
    },
    UI::WorldPlacementCursorElementProfile{
        UI::SkinId::Cursor04,
        {{
            {-96.0f, -32.0f},
            {64.0f, -32.0f},
            {-96.0f, 48.0f},
            {64.0f, 48.0f},
        }},
    },
};

const UI::EntityUiProfile houseWorldUi{
    {},
    {},
    UI::WorldPlacementCursorElementProfile{
        UI::SkinId::Cursor04,
        {{
            {-64.0f, -16.0f},
            {32.0f, -16.0f},
            {-64.0f, 48.0f},
            {32.0f, 48.0f},
        }},
    },
};

const UI::EntityUiProfile pawnWorldUi{
    {},
    {},
    std::nullopt,
    UI::PawnToolPaletteProfile{
        // The LDtk Pawn selection is 96x96 inside its 192x192 frame.
        {{-48.0f, -80.0f}, {96.0f, 96.0f}},
        {{
            {
                UI::SkinId::Tool01,
                PawnJob::Builder,
                {-64.0f, -96.0f},
                {{-64.0f, -96.0f}, {32.0f, 32.0f}},
            },
            {
                UI::SkinId::Tool02,
                PawnJob::Lumberjack,
                {-32.0f, -96.0f},
                {{-32.0f, -96.0f}, {32.0f, 32.0f}},
            },
            {
                UI::SkinId::Tool03,
                PawnJob::Butcher,
                {0.0f, -96.0f},
                {{0.0f, -96.0f}, {32.0f, 32.0f}},
            },
            {
                UI::SkinId::Tool04,
                PawnJob::Miner,
                {32.0f, -96.0f},
                {{32.0f, -96.0f}, {32.0f, 32.0f}},
            },
        }},
    },
    UI::PawnBuildingMenuProfile{
        {{
            {
                BuildingArchetype::House,
                "House",
                {{-144.0f, -136.0f}, {88.0f, 32.0f}},
            },
            {
                BuildingArchetype::Castle,
                "Castle",
                {{-44.0f, -136.0f}, {88.0f, 32.0f}},
            },
            {
                BuildingArchetype::Barrack,
                "Barrack",
                {{56.0f, -136.0f}, {88.0f, 32.0f}},
            },
        }},
    },
};
}

namespace UI
{
const EntityUiProfile& entityUiProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return heroWorldUi;
    case EntityKind::Castle:
        return castleWorldUi;
    case EntityKind::Barrack:
        return barrackWorldUi;
    case EntityKind::House:
        return houseWorldUi;
    case EntityKind::Pawn:
        return pawnWorldUi;
    default:
        return noWorldUi;
    }
}
}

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
    default:
        return noWorldUi;
    }
}
}

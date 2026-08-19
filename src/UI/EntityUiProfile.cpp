#include "EntityUiProfile.hpp"

namespace
{
const UI::EntityUiProfile emptyProfile;

const UI::EntityUiProfile heroProfile{
    {},
    {
        {
            UI::SkinId::SmallBarBase,
            UI::SkinId::SmallBarFill,
            // Hero's runtime visual pivot is local (96, 128). This places
            // the bar's center anchor at the requested local (96, 40).
            {0.0f, -88.0f},
            {0.5f, 0.5f},
            2,
            0.8f,
            {59.0f, 0.0f},
            138.0f,
        },
    },
};

const UI::EntityUiProfile castleProfile{
    {},
    {
        {
            UI::SkinId::BigBarBase,
            UI::SkinId::BigBarFill,
            // The Castle transform is its LDtk pivot at local (160, 160).
            // This offset places the widget anchor at Castle local (160, 32).
            {0.0f, -176.0f},
            {0.5f, 0.5f},
            3,
            0.8f,
            {51.0f, 0.0f},
            218.0f,
        },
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
        return heroProfile;
    case EntityKind::Castle:
        return castleProfile;
    default:
        return emptyProfile;
    }
}
}

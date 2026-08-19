#include "EntityUiProfile.hpp"

#include "../Prefab/EntityPrefabCatalog.hpp"

namespace UI
{
const EntityUiProfile& entityUiProfile(EntityKind kind)
{
    return Prefabs::entityPrefab(kind).worldUi;
}
}

#pragma once

#include "../Entity/AttackComponent.hpp"

namespace Gameplay
{
// Returns nullptr when the archetype cannot initiate an attack.
[[nodiscard]] const AttackProfile* combatProfile(EntityKind kind);
}

#include "EntityAssemblyCatalog.hpp"

#include "../Gameplay/CombatProfileCatalog.hpp"
#include "../Gameplay/MovementProfileCatalog.hpp"
#include "../Physics/CollisionProfileCatalog.hpp"

#include <array>
#include <utility>

namespace
{
constexpr std::array<EntityKind, 19> entityKinds{
    EntityKind::Unknown,
    EntityKind::Hero,
    EntityKind::Warrior,
    EntityKind::Lancer,
    EntityKind::Sheep,
    EntityKind::Tree,
    EntityKind::Tree2,
    EntityKind::Tree4,
    EntityKind::Tree7,
    EntityKind::Bushe1,
    EntityKind::Bushe2,
    EntityKind::Bushe3,
    EntityKind::Bushe4,
    EntityKind::Castle,
    EntityKind::Barrack,
    EntityKind::RampRight,
    EntityKind::RampLeft,
    EntityKind::Pawn,
    EntityKind::House,
};

void applyRuntimeDefinition(EntityAssemblyProfile& profile)
{
    switch (profile.kind)
    {
    case EntityKind::Hero:
        profile.health = HealthComponentDefinition{100.0f};
        break;
    case EntityKind::Castle:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            // Castle pivot is local (160, 160). The placement footprint spans
            // local x=[0, 320] and y=[160, 224].
            {{-160.0f, 0.0f}, {320.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        };
        break;
    case EntityKind::Barrack:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            // Barrack pivot is local (96, 160).
            {{-96.0f, 0.0f}, {192.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        };
        break;
    case EntityKind::Pawn:
        profile.pawn = true;
        break;
    case EntityKind::House:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            {{-64.0f, 0.0f}, {128.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        };
        break;
    default:
        break;
    }
}
}

namespace Bootstrap
{
std::vector<EntityAssemblyProfile> EntityAssemblyCatalog::build() const
{
    std::vector<EntityAssemblyProfile> result;
    result.reserve(entityKinds.size());
    for (const EntityKind kind : entityKinds)
    {
        EntityAssemblyProfile profile;
        profile.kind = kind;
        if (const Gameplay::MovementProfile* movement =
                Gameplay::movementProfile(kind))
        {
            profile.movementSpeed = movement->speed;
        }
        if (const AttackProfile* combat = Gameplay::combatProfile(kind))
        {
            profile.attack = *combat;
        }
        if (const Physics::CollisionProfile* collision =
                Physics::collisionProfile(kind))
        {
            profile.defaultEllipse = collision->ellipse;
        }
        applyRuntimeDefinition(profile);
        result.push_back(std::move(profile));
    }
    return result;
}
}

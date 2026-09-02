#include "EntityAssemblyCatalog.hpp"

#include "../Gameplay/CombatProfileCatalog.hpp"
#include "../Gameplay/MovementProfileCatalog.hpp"
#include "../Gameplay/ResourceProfileCatalog.hpp"
#include "../Physics/CollisionProfileCatalog.hpp"

#include <array>
#include <utility>

namespace
{
constexpr std::array<EntityKind, 25> entityKinds{
    EntityKind::Unknown,
    EntityKind::Hero,
    EntityKind::Warrior,
    EntityKind::Lancer,
    EntityKind::Sheep,
    EntityKind::Tree1,
    EntityKind::Tree2,
    EntityKind::Tree3,
    EntityKind::Tree4,
    EntityKind::Gold1,
    EntityKind::Gold2,
    EntityKind::Gold3,
    EntityKind::Gold4,
    EntityKind::Gold5,
    EntityKind::Gold6,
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
    case EntityKind::Lancer:
        profile.health = HealthComponentDefinition{100.0f};
        break;
    case EntityKind::Castle:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            // Cursor04 outer frame: local x=[-160, 160], y=[-64, 64].
            {{-160.0f, -64.0f}, {320.0f, 128.0f}},
            64.0f,
            0.3f,
            true,
        };
        break;
    case EntityKind::Barrack:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            // Cursor04 outer frame: local x=[-96, 96], y=[-64, 48].
            {{-96.0f, -64.0f}, {192.0f, 112.0f}},
            64.0f,
            0.3f,
            true,
        };
        break;
    case EntityKind::Pawn:
        profile.pawn = true;
        profile.worker = true;
        profile.navigationAgent = true;
        profile.agentOrders = true;
        break;
    case EntityKind::House:
        profile.health = HealthComponentDefinition{100.0f};
        profile.building = BuildingComponentDefinition{
            // Cursor04 outer frame: local x=[-64, 64], y=[-48, 48].
            {{-64.0f, -48.0f}, {128.0f, 96.0f}},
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
        if (isUnitKind(kind))
        {
            profile.interactionAreaOrientation =
                AreaOrientationPolicy::MirrorHorizontal;
            profile.attackRangeOrientation =
                AreaOrientationPolicy::MirrorHorizontal;
        }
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
        if (const Gameplay::ResourceSourceProfile* resource =
                Gameplay::resourceSourceProfile(kind))
        {
            profile.health = resource->health;
            profile.resourceSource = resource->source;
        }
        applyRuntimeDefinition(profile);
        result.push_back(std::move(profile));
    }
    return result;
}
}

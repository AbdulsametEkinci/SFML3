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

// Overrides that can't come from a single gameplay/physics/resource catalog:
// health, building geometry, and the agent capability flags. Kind is indexed
// directly into this table, so adding a new authored kind is a data row, not a
// switch case.
constexpr float defaultUnitHealth = 100.0f;
// The playable Hero keeps its 1500 HP even though Warriors/Lancers share the
// default unit profile.
constexpr float heroHealth = 15000.0f;

struct RuntimeArchetypePatch
{
    std::optional<HealthComponentDefinition> health;
    std::optional<BuildingComponentDefinition> building;
    bool pawn = false;
    bool worker = false;
    bool navigationAgent = false;
    bool agentOrders = false;
};

const std::array<RuntimeArchetypePatch, 25> runtimeArchetypePatches{
    // Unknown
    RuntimeArchetypePatch{},
    // Hero
    RuntimeArchetypePatch{HealthComponentDefinition{heroHealth}},
    // Warrior (combat unit, same hittable profile as Lancer)
    RuntimeArchetypePatch{HealthComponentDefinition{defaultUnitHealth}},
    // Lancer
    RuntimeArchetypePatch{HealthComponentDefinition{defaultUnitHealth}},
    // Sheep
    RuntimeArchetypePatch{},
    // Tree1..Tree4
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    // Gold1..Gold6
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    // Bushe1..Bushe4
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    RuntimeArchetypePatch{},
    // Castle (Cursor04 outer frame: local x=[-160,160], y=[-64,64])
    RuntimeArchetypePatch{
        HealthComponentDefinition{defaultUnitHealth},
        BuildingComponentDefinition{
            {{-160.0f, -64.0f}, {320.0f, 128.0f}},
            64.0f,
            0.3f,
            true,
        }},
    // Barrack (Cursor04 outer frame: local x=[-96,96], y=[-64,48])
    RuntimeArchetypePatch{
        HealthComponentDefinition{defaultUnitHealth},
        BuildingComponentDefinition{
            {{-96.0f, -64.0f}, {192.0f, 112.0f}},
            64.0f,
            0.3f,
            true,
        }},
    // RampRight
    RuntimeArchetypePatch{},
    // RampLeft
    RuntimeArchetypePatch{},
    // Pawn
    RuntimeArchetypePatch{{}, {}, true, true, true, true},
    // House (Cursor04 outer frame: local x=[-64,64], y=[-48,48])
    RuntimeArchetypePatch{
        HealthComponentDefinition{defaultUnitHealth},
        BuildingComponentDefinition{
            {{-64.0f, -48.0f}, {128.0f, 96.0f}},
            64.0f,
            0.3f,
            true,
        }},
};

void applyRuntimeDefinition(EntityAssemblyProfile& profile)
{
    const RuntimeArchetypePatch& patch =
        runtimeArchetypePatches[static_cast<std::size_t>(profile.kind)];

    if (patch.health)
    {
        profile.health = *patch.health;
    }
    if (patch.building)
    {
        profile.building = *patch.building;
    }
    profile.pawn = patch.pawn;
    profile.worker = patch.worker;
    profile.navigationAgent = patch.navigationAgent;
    profile.agentOrders = patch.agentOrders;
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

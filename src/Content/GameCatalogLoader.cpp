#include "GameCatalogLoader.hpp"

#include "../Utility/SimpleJson.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <sstream>
#include <string_view>

namespace
{
using namespace std::string_view_literals;
using Json = SimpleJson::Value;
using AnimationAssets =
    std::map<std::string, Rendering::AlternateAnimationAsset>;

bool fail(std::string& error, const std::string& message)
{
    error = "[GameCatalog] " + message;
    return false;
}

template <typename Enum, std::size_t Size>
std::optional<Enum> enumValue(
    std::string_view value,
    const std::array<std::pair<std::string_view, Enum>, Size>& values)
{
    const auto found = std::find_if(
        values.begin(),
        values.end(),
        [value](const auto& candidate)
        {
            return candidate.first == value;
        });
    return found != values.end()
               ? std::optional<Enum>{found->second}
               : std::nullopt;
}

std::optional<EntityKind> entityKind(std::string_view value)
{
    static constexpr std::array values{
        std::pair{"Unknown"sv, EntityKind::Unknown},
        std::pair{"Hero"sv, EntityKind::Hero},
        std::pair{"Warrior"sv, EntityKind::Warrior},
        std::pair{"Lancer"sv, EntityKind::Lancer},
        std::pair{"Sheep"sv, EntityKind::Sheep},
        std::pair{"Tree1"sv, EntityKind::Tree1},
        std::pair{"Tree2"sv, EntityKind::Tree2},
        std::pair{"Tree3"sv, EntityKind::Tree3},
        std::pair{"Tree4"sv, EntityKind::Tree4},
        std::pair{"Gold1"sv, EntityKind::Gold1},
        std::pair{"Gold2"sv, EntityKind::Gold2},
        std::pair{"Gold3"sv, EntityKind::Gold3},
        std::pair{"Gold4"sv, EntityKind::Gold4},
        std::pair{"Gold5"sv, EntityKind::Gold5},
        std::pair{"Gold6"sv, EntityKind::Gold6},
        std::pair{"Bushe1"sv, EntityKind::Bushe1},
        std::pair{"Bushe2"sv, EntityKind::Bushe2},
        std::pair{"Bushe3"sv, EntityKind::Bushe3},
        std::pair{"Bushe4"sv, EntityKind::Bushe4},
        std::pair{"Castle"sv, EntityKind::Castle},
        std::pair{"Barrack"sv, EntityKind::Barrack},
        std::pair{"RampRight"sv, EntityKind::RampRight},
        std::pair{"RampLeft"sv, EntityKind::RampLeft},
        std::pair{"Pawn"sv, EntityKind::Pawn},
        std::pair{"House"sv, EntityKind::House},
        std::pair{"Archer"sv, EntityKind::Archer},
        std::pair{"Tower"sv, EntityKind::Tower},
        std::pair{"Rock"sv, EntityKind::Rock},
        std::pair{"WaterRock"sv, EntityKind::WaterRock},
    };
    return enumValue(value, values);
}

std::optional<Rendering::AsepriteAnimationId> animationId(
    std::string_view value)
{
    using Id = Rendering::AsepriteAnimationId;
    static constexpr std::array values{
        std::pair{"None"sv, Id::None},
        std::pair{"WarriorIdle"sv, Id::WarriorIdle},
        std::pair{"WarriorRun"sv, Id::WarriorRun},
        std::pair{"WarriorAttack1"sv, Id::WarriorAttack1},
        std::pair{"WarriorAttack2"sv, Id::WarriorAttack2},
        std::pair{"LancerIdle"sv, Id::LancerIdle},
        std::pair{"LancerRun"sv, Id::LancerRun},
        std::pair{"LancerUpAttack"sv, Id::LancerUpAttack},
        std::pair{"LancerUpRightAttack"sv, Id::LancerUpRightAttack},
        std::pair{"LancerRightAttack"sv, Id::LancerRightAttack},
        std::pair{"LancerDownRightAttack"sv, Id::LancerDownRightAttack},
        std::pair{"LancerDownAttack"sv, Id::LancerDownAttack},
        std::pair{"ArcherIdle"sv, Id::ArcherIdle},
        std::pair{"ArcherRun"sv, Id::ArcherRun},
        std::pair{"ArcherShoot"sv, Id::ArcherShoot},
        std::pair{"ArcherArrow"sv, Id::ArcherArrow},
        std::pair{"PawnIdle"sv, Id::PawnIdle},
        std::pair{"PawnIdleHammer"sv, Id::PawnIdleHammer},
        std::pair{"PawnRunHammer"sv, Id::PawnRunHammer},
        std::pair{"PawnInteractHammer"sv, Id::PawnInteractHammer},
        std::pair{"PawnIdleAxe"sv, Id::PawnIdleAxe},
        std::pair{"PawnRunAxe"sv, Id::PawnRunAxe},
        std::pair{"PawnInteractAxe"sv, Id::PawnInteractAxe},
        std::pair{"PawnIdleKnife"sv, Id::PawnIdleKnife},
        std::pair{"PawnRunKnife"sv, Id::PawnRunKnife},
        std::pair{"PawnInteractKnife"sv, Id::PawnInteractKnife},
        std::pair{"PawnIdlePickaxe"sv, Id::PawnIdlePickaxe},
        std::pair{"PawnRunPickaxe"sv, Id::PawnRunPickaxe},
        std::pair{"PawnInteractPickaxe"sv, Id::PawnInteractPickaxe},
        std::pair{"PawnRunWood"sv, Id::PawnRunWood},
        std::pair{"PawnRunMeat"sv, Id::PawnRunMeat},
        std::pair{"PawnRunGold"sv, Id::PawnRunGold},
        std::pair{"SheepIdle"sv, Id::SheepIdle},
        std::pair{"Tree1"sv, Id::Tree1},
        std::pair{"Tree2"sv, Id::Tree2},
        std::pair{"Tree3"sv, Id::Tree3},
        std::pair{"Tree4"sv, Id::Tree4},
        std::pair{"Bush1"sv, Id::Bush1},
        std::pair{"Bush2"sv, Id::Bush2},
        std::pair{"Bush3"sv, Id::Bush3},
        std::pair{"Bush4"sv, Id::Bush4},
        std::pair{"WaterFoam"sv, Id::WaterFoam},
        std::pair{"GoldHighlight"sv, Id::GoldHighlight},
        std::pair{"GoldStone1Highlight"sv, Id::GoldStone1Highlight},
        std::pair{"GoldStone2Highlight"sv, Id::GoldStone2Highlight},
        std::pair{"GoldStone3Highlight"sv, Id::GoldStone3Highlight},
        std::pair{"GoldStone4Highlight"sv, Id::GoldStone4Highlight},
        std::pair{"GoldStone5Highlight"sv, Id::GoldStone5Highlight},
        std::pair{"GoldStone6Highlight"sv, Id::GoldStone6Highlight},
    };
    return enumValue(value, values);
}

std::optional<PawnJob> pawnJob(std::string_view value)
{
    static constexpr std::array values{
        std::pair{"Unassigned"sv, PawnJob::Unassigned},
        std::pair{"Builder"sv, PawnJob::Builder},
        std::pair{"Lumberjack"sv, PawnJob::Lumberjack},
        std::pair{"Butcher"sv, PawnJob::Butcher},
        std::pair{"Miner"sv, PawnJob::Miner},
    };
    return enumValue(value, values);
}

std::optional<ResourceKind> resourceKind(std::string_view value)
{
    static constexpr std::array values{
        std::pair{"Wood"sv, ResourceKind::Wood},
        std::pair{"Meat"sv, ResourceKind::Meat},
        std::pair{"Gold"sv, ResourceKind::Gold},
    };
    return enumValue(value, values);
}

std::optional<AreaOrientationPolicy> orientation(std::string_view value)
{
    static constexpr std::array values{
        std::pair{"Fixed"sv, AreaOrientationPolicy::Fixed},
        std::pair{"MirrorHorizontal"sv,
                  AreaOrientationPolicy::MirrorHorizontal},
        std::pair{"HorizontalTwoWay"sv,
                  AreaOrientationPolicy::HorizontalTwoWay},
        std::pair{"EightWay"sv, AreaOrientationPolicy::EightWay},
    };
    return enumValue(value, values);
}

std::optional<FacingDirection> facingDirection(std::string_view value)
{
    static constexpr std::array values{
        std::pair{"Right"sv, FacingDirection::Right},
        std::pair{"DownRight"sv, FacingDirection::DownRight},
        std::pair{"Down"sv, FacingDirection::Down},
        std::pair{"DownLeft"sv, FacingDirection::DownLeft},
        std::pair{"Left"sv, FacingDirection::Left},
        std::pair{"UpLeft"sv, FacingDirection::UpLeft},
        std::pair{"Up"sv, FacingDirection::Up},
        std::pair{"UpRight"sv, FacingDirection::UpRight},
    };
    return enumValue(value, values);
}

std::optional<UI::SkinId> skinId(std::string_view value)
{
    using Id = UI::SkinId;
    static constexpr std::array values{
        std::pair{"BigBarBase"sv, Id::BigBarBase},
        std::pair{"BigBarFill"sv, Id::BigBarFill},
        std::pair{"SmallBarBase"sv, Id::SmallBarBase},
        std::pair{"SmallBarFill"sv, Id::SmallBarFill},
        std::pair{"Cursor04"sv, Id::Cursor04},
        std::pair{"Tool01"sv, Id::Tool01},
        std::pair{"Tool02"sv, Id::Tool02},
        std::pair{"Tool03"sv, Id::Tool03},
        std::pair{"Tool04"sv, Id::Tool04},
    };
    return enumValue(value, values);
}

std::optional<BuildingArchetype> buildingArchetype(
    std::string_view value)
{
    static constexpr std::array values{
        std::pair{"House"sv, BuildingArchetype::House},
        std::pair{"Castle"sv, BuildingArchetype::Castle},
        std::pair{"Barrack"sv, BuildingArchetype::Barrack},
        std::pair{"Tower"sv, BuildingArchetype::Tower},
    };
    return enumValue(value, values);
}

bool readVector2f(
    const Json& value,
    sf::Vector2f& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isArray() || value.asArray().size() != 2 ||
        !value.asArray()[0].isNumber() ||
        !value.asArray()[1].isNumber())
    {
        return fail(error, context + " must be [x, y]");
    }
    result = {
        static_cast<float>(value.asArray()[0].asDouble()),
        static_cast<float>(value.asArray()[1].asDouble()),
    };
    return true;
}

bool readVector2i(
    const Json& value,
    sf::Vector2i& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isArray() || value.asArray().size() != 2 ||
        !value.asArray()[0].isNumber() ||
        !value.asArray()[1].isNumber())
    {
        return fail(error, context + " must be [x, y]");
    }
    result = {
        value.asArray()[0].asInt(),
        value.asArray()[1].asInt(),
    };
    return true;
}

bool readRect(
    const Json& value,
    sf::FloatRect& result,
    std::string& error,
    const std::string& context)
{
    sf::Vector2f position;
    sf::Vector2f size;
    if (!value.isObject() ||
        !readVector2f(
            value.get("position"), position, error, context + ".position") ||
        !readVector2f(
            value.get("size"), size, error, context + ".size"))
    {
        return false;
    }
    result = {position, size};
    return true;
}

bool readEllipse(
    const Json& value,
    EllipseCollider& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject() ||
        !readVector2f(
            value.get("size"), result.size, error, context + ".size"))
    {
        return false;
    }
    if (value.contains("offset") &&
        !readVector2f(
            value.get("offset"), result.localCenter, error,
            context + ".offset"))
    {
        return false;
    }
    return true;
}

bool readAnimationAsset(
    const Json& value,
    Rendering::AlternateAnimationAsset& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject() ||
        !value.get("uid").isNumber() ||
        !value.get("identifier").isString())
    {
        return fail(error, context + " has an invalid animation asset");
    }
    result = {};
    result.tilesetUid = value.get("uid").asInt();
    result.identifier = value.get("identifier").asString();
    if (value.get("animation").isString())
    {
        const auto id = animationId(value.get("animation").asString());
        if (!id)
        {
            return fail(
                error,
                context + " uses unknown animation " +
                    value.get("animation").asString());
        }
        result.animationId = *id;
        return true;
    }

    Rendering::ExportedSpriteStripAsset strip;
    if (!value.get("texturePath").isString() ||
        !readVector2i(
            value.get("frameSize"), strip.frameSize,
            error, context + ".frameSize"))
    {
        return fail(error, context + " has no animation or sprite strip");
    }
    strip.texturePath = value.get("texturePath").asString();
    strip.frameCount = value.get("frameCount").asInt();
    strip.secondsPerFrame = static_cast<float>(
        value.get("secondsPerFrame").asDouble());
    if (strip.frameSize.x <= 0 || strip.frameSize.y <= 0 ||
        strip.frameCount <= 0 || strip.secondsPerFrame <= 0.0f)
    {
        return fail(error, context + " has invalid sprite strip metadata");
    }
    result.exportedStrip = std::move(strip);
    return true;
}

bool readAssetReference(
    const Json& value,
    const AnimationAssets& assets,
    std::optional<Rendering::AlternateAnimationAsset>& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isString())
    {
        return fail(error, context + " must reference an animation asset");
    }
    const auto found = assets.find(value.asString());
    if (found == assets.end())
    {
        return fail(error, context + " references unknown asset " + value.asString());
    }
    result = found->second;
    return true;
}

bool readDefenceImpactResponse(
    const Json& value,
    DefenceImpactResponseProfile& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject())
    {
        return fail(error, context + " must be an object");
    }
    result.blocks = value.get("blocks").asBool(false);
    result.knockbackMultiplier = static_cast<float>(
        value.get("knockbackMultiplier").asDouble(1.0));
    if (result.knockbackMultiplier < 0.0f)
    {
        return fail(error, context + " contains a negative multiplier");
    }
    return true;
}

bool readAttack(
    const Json& value,
    AttackProfile& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject())
    {
        return fail(error, context + " must be an object");
    }
    result.duration = static_cast<float>(value.get("duration").asDouble());
    result.minimumInterval = static_cast<float>(
        value.get("minimumInterval").asDouble(result.duration));
    result.impactFraction = static_cast<float>(
        value.get("impactFraction").asDouble(0.5));
    result.variantCount = value.get("variantCount").asInt(1);
    result.emitsSwingCue = value.get("emitsSwingCue").asBool(true);

    const Json& area = value.get("area");
    const std::string shape = area.get("shape").asStringOr("");
    if (shape == "Ellipse")
    {
        result.area.shape = AttackAreaShape::Ellipse;
    }
    else if (shape == "DirectionalSector")
    {
        result.area.shape = AttackAreaShape::DirectionalSector;
    }
    else
    {
        return fail(error, context + ".area has unknown shape " + shape);
    }
    if (!readVector2f(
            area.get("center"), result.area.localCenter, error,
            context + ".area.center") ||
        !readVector2f(
            area.get("radii"), result.area.radii, error,
            context + ".area.radii"))
    {
        return false;
    }
    if (area.contains("orientation"))
    {
        const auto parsed = orientation(
            area.get("orientation").asStringOr(""));
        if (!parsed)
        {
            return fail(error, context + ".area has invalid orientation");
        }
        result.area.orientation = *parsed;
    }
    result.area.sweepDegrees = static_cast<float>(
        area.get("sweepDegrees").asDouble(360.0));

    const Json& target = value.get("target");
    if (target.isObject())
    {
        if (target.contains("entityKind"))
        {
            const auto kind = entityKind(
                target.get("entityKind").asStringOr(""));
            if (!kind)
            {
                return fail(error, context + ".target has invalid entityKind");
            }
            result.target.entityKind = *kind;
        }
        result.target.maximumDepthDelta =
            target.get("maximumDepthDelta").asInt(0);
    }

    const Json& effect = value.get("effect");
    const std::string effectKind = effect.get("kind").asStringOr("None");
    if (effectKind == "None")
    {
        result.effect.kind = AttackEffectKind::None;
    }
    else if (effectKind == "Knockback")
    {
        result.effect.kind = AttackEffectKind::Knockback;
    }
    else
    {
        return fail(error, context + ".effect has invalid kind");
    }
    result.effect.duration = static_cast<float>(
        effect.get("duration").asDouble());
    result.effect.damage = static_cast<float>(
        effect.get("damage").asDouble());

    const Json& projectile = value.get("projectile");
    if (projectile.isObject())
    {
        ProjectileAttackProfile profile;
        const std::string kind = projectile.get("kind").asStringOr("");
        if (kind != "Arrow")
        {
            return fail(error, context + ".projectile has invalid kind");
        }
        profile.kind = ProjectileKind::Arrow;
        profile.speed = static_cast<float>(projectile.get("speed").asDouble());
        profile.minimumFlightDuration = static_cast<float>(
            projectile.get("minimumFlightDuration").asDouble());
        profile.maximumFlightDuration = static_cast<float>(
            projectile.get("maximumFlightDuration").asDouble());
        profile.collisionRadius = static_cast<float>(
            projectile.get("collisionRadius").asDouble());
        profile.arcHeightScale = static_cast<float>(
            projectile.get("arcHeightScale").asDouble());
        profile.minimumArcHeight = static_cast<float>(
            projectile.get("minimumArcHeight").asDouble());
        profile.maximumArcHeight = static_cast<float>(
            projectile.get("maximumArcHeight").asDouble());
        if (!readVector2f(
                projectile.get("rightLaunchOffset"),
                profile.rightLaunchOffset,
                error,
                context + ".projectile.rightLaunchOffset") ||
            !readVector2f(
                projectile.get("leftLaunchOffset"),
                profile.leftLaunchOffset,
                error,
                context + ".projectile.leftLaunchOffset"))
        {
            return false;
        }
        result.projectile = profile;
    }
    return true;
}

bool readAssembly(
    const Json& value,
    EntityAssemblyProfile& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject())
    {
        return fail(error, context + " must be an object");
    }
    if (value.contains("movementSpeed"))
    {
        result.movementSpeed = static_cast<float>(
            value.get("movementSpeed").asDouble());
    }
    if (value.contains("health"))
    {
        result.health = HealthComponentDefinition{
            static_cast<float>(value.get("health").asDouble())};
    }
    if (value.contains("collision"))
    {
        EllipseCollider ellipse;
        if (!readEllipse(
                value.get("collision"), ellipse, error,
                context + ".collision"))
        {
            return false;
        }
        result.defaultEllipse = ellipse;
    }
    if (value.contains("interactRange"))
    {
        EllipseCollider ellipse;
        if (!readEllipse(
                value.get("interactRange"), ellipse, error,
                context + ".interactRange"))
        {
            return false;
        }
        result.interactRange = ellipse;
    }
    const Json& orientations = value.get("orientations");
    if (orientations.isObject())
    {
        struct Target
        {
            const char* name;
            AreaOrientationPolicy* value;
        };
        const std::array targets{
            Target{"interaction", &result.interactionAreaOrientation},
            Target{"attackRange", &result.attackRangeOrientation},
            Target{"damageArea", &result.damageAreaOrientation},
        };
        for (const Target& target : targets)
        {
            if (!orientations.contains(target.name))
            {
                continue;
            }
            const auto parsed = orientation(
                orientations.get(target.name).asStringOr(""));
            if (!parsed)
            {
                return fail(
                    error,
                    context + ".orientations." + target.name +
                        " is invalid");
            }
            *target.value = *parsed;
        }
    }
    const Json& capabilities = value.get("capabilities");
    if (capabilities.isObject())
    {
        result.pawn = capabilities.get("pawn").asBool(false);
        result.worker = capabilities.get("worker").asBool(false);
        result.combatAi = capabilities.get("combatAi").asBool(false);
        result.navigationAgent =
            capabilities.get("navigationAgent").asBool(false);
        const std::string rampTraffic =
            capabilities.get("rampTraffic").asStringOr("Exclusive");
        if (rampTraffic == "Exclusive")
        {
            result.rampTraffic = RampTrafficPolicy::Exclusive;
        }
        else if (rampTraffic == "Convoy")
        {
            result.rampTraffic = RampTrafficPolicy::Convoy;
        }
        else
        {
            return fail(
                error,
                context + ".capabilities has invalid rampTraffic");
        }
        result.agentOrders =
            capabilities.get("agentOrders").asBool(false);
        if (capabilities.contains("inventoryCapacity"))
        {
            result.workerInventoryCapacity =
                capabilities.get("inventoryCapacity").asInt();
        }
    }
    const Json& building = value.get("building");
    if (building.isObject())
    {
        BuildingComponentDefinition definition;
        if (!readRect(
                building.get("placementBounds"),
                definition.placementBounds,
                error,
                context + ".building.placementBounds"))
        {
            return false;
        }
        definition.interactionDistance = static_cast<float>(
            building.get("interactionDistance").asDouble());
        definition.previewOpacity = static_cast<float>(
            building.get("previewOpacity").asDouble(0.3));
        definition.startsConstructed =
            building.get("startsConstructed").asBool(false);
        definition.constructionDuration = static_cast<float>(
            building.get("constructionDuration").asDouble(10.0));
        result.building = definition;
    }
    const Json& resource = value.get("resourceSource");
    if (resource.isObject())
    {
        const auto kind = resourceKind(
            resource.get("kind").asStringOr(""));
        if (!kind)
        {
            return fail(error, context + ".resourceSource has invalid kind");
        }
        ResourceSourceDefinition definition;
        definition.kind = *kind;
        definition.yieldPerHit = resource.get("yieldPerHit").asInt();
        if (resource.contains("depletedCollider") &&
            !readEllipse(
                resource.get("depletedCollider"),
                definition.depletedCollider,
                error,
                context + ".resourceSource.depletedCollider"))
        {
            return false;
        }
        const std::string policy =
            resource.get("depletionPolicy").asStringOr("RemainInWorld");
        if (policy == "RemainInWorld")
        {
            definition.depletionPolicy =
                ResourceDepletionPolicy::RemainInWorld;
        }
        else if (policy == "RemoveEntity")
        {
            definition.depletionPolicy =
                ResourceDepletionPolicy::RemoveEntity;
        }
        else
        {
            return fail(error, context + ".resourceSource has invalid policy");
        }
        result.resourceSource = definition;
    }
    if (value.contains("attack"))
    {
        AttackProfile profile;
        if (!readAttack(
                value.get("attack"), profile, error,
                context + ".attack"))
        {
            return false;
        }
        result.attack = profile;
    }
    const Json& damageReceiver = value.get("damageReceiver");
    if (damageReceiver.isObject())
    {
        DamageReceiverProfile profile;
        for (const Json& item : damageReceiver.get("byAttacker").asArray())
        {
            const auto attacker = entityKind(
                item.get("attackerKind").asStringOr(""));
            const float damage = static_cast<float>(
                item.get("damage").asDouble(-1.0));
            if (!attacker || *attacker == EntityKind::Unknown ||
                damage < 0.0f)
            {
                return fail(
                    error,
                    context + ".damageReceiver.byAttacker is invalid");
            }
            const bool duplicate = std::any_of(
                profile.byAttacker.begin(),
                profile.byAttacker.end(),
                [attacker](const IncomingDamageRule& rule)
                {
                    return rule.attackerKind == *attacker;
                });
            if (duplicate)
            {
                return fail(
                    error,
                    context + ".damageReceiver has duplicate attackerKind");
            }
            profile.byAttacker.push_back({*attacker, damage});
        }
        if (profile.byAttacker.empty())
        {
            return fail(
                error,
                context + ".damageReceiver.byAttacker cannot be empty");
        }
        result.damageReceiver = std::move(profile);
    }
    const Json& defence = value.get("defence");
    if (defence.isObject())
    {
        DefenceProfile profile;
        profile.guardArcDegrees = static_cast<float>(
            defence.get("guardArcDegrees").asDouble(180.0));
        profile.damageReduction = static_cast<float>(
            defence.get("damageReduction").asDouble());
        const auto parsedOrientation = orientation(
            defence.get("orientation").asStringOr(
                "HorizontalTwoWay"));
        if (!parsedOrientation || profile.guardArcDegrees < 0.0f ||
            profile.guardArcDegrees > 360.0f ||
            profile.damageReduction < 0.0f)
        {
            return fail(error, context + ".defence is invalid");
        }
        profile.orientation = *parsedOrientation;

        if (defence.get("direct").isObject() &&
            !readDefenceImpactResponse(
                defence.get("direct"),
                profile.direct,
                error,
                context + ".defence.direct"))
        {
            return false;
        }
        if (defence.get("projectile").isObject() &&
            !readDefenceImpactResponse(
                defence.get("projectile"),
                profile.projectile,
                error,
                context + ".defence.projectile"))
        {
            return false;
        }

        for (const Json& item : defence.get("matchups").asArray())
        {
            const auto attacker = entityKind(
                item.get("attackerKind").asStringOr(""));
            if (!attacker || *attacker == EntityKind::Unknown)
            {
                return fail(
                    error,
                    context + ".defence.matchups has invalid attackerKind");
            }
            DefenceMatchupProfile matchup;
            matchup.attackerKind = *attacker;
            if (item.get("direct").isObject())
            {
                DefenceImpactResponseProfile response;
                if (!readDefenceImpactResponse(
                        item.get("direct"),
                        response,
                        error,
                        context + ".defence.matchups.direct"))
                {
                    return false;
                }
                matchup.direct = response;
            }
            if (item.get("projectile").isObject())
            {
                DefenceImpactResponseProfile response;
                if (!readDefenceImpactResponse(
                        item.get("projectile"),
                        response,
                        error,
                        context + ".defence.matchups.projectile"))
                {
                    return false;
                }
                matchup.projectile = response;
            }
            if (!matchup.direct && !matchup.projectile)
            {
                return fail(
                    error,
                    context + ".defence.matchups needs direct or projectile");
            }
            profile.matchups.push_back(std::move(matchup));
        }

        const Json& collision = defence.get("collision");
        if (collision.isObject())
        {
            DefenceCollisionProfile collisionProfile;
            if (!readEllipse(
                    collision,
                    collisionProfile.shape,
                    error,
                    context + ".defence.collision"))
            {
                return false;
            }
            collisionProfile.forwardOffset = static_cast<float>(
                collision.get("forwardOffset").asDouble());
            if (collisionProfile.forwardOffset < 0.0f)
            {
                return fail(
                    error,
                    context + ".defence.collision is invalid");
            }
            profile.collision = collisionProfile;
        }
        result.defence = profile;
    }
    const Json& garrison = value.get("garrisonSlot");
    if (garrison.isObject())
    {
        const auto occupant = entityKind(
            garrison.get("automaticOccupant").asStringOr(""));
        GarrisonSlotDefinition definition;
        if (!occupant || *occupant == EntityKind::Unknown)
        {
            return fail(
                error,
                context + ".garrisonSlot has invalid automaticOccupant");
        }
        if (!readVector2f(
                garrison.get("localOffset"),
                definition.localOffset,
                error,
                context + ".garrisonSlot.localOffset"))
        {
            return false;
        }
        definition.automaticOccupant = *occupant;
        definition.levelDelta = garrison.get("levelDelta").asInt();
        definition.spawnWhenConstructed =
            garrison.get("spawnWhenConstructed").asBool(false);
        definition.destroyOccupantWithHost =
            garrison.get("destroyOccupantWithHost").asBool(true);
        result.garrisonSlot = definition;
    }
    return true;
}

bool readPartition(
    const Json& value,
    Rendering::SpritePartitionProfile& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isArray() || value.asArray().empty())
    {
        return fail(error, context + " must contain at least one slice");
    }
    result.rules.clear();
    for (const Json& item : value.asArray())
    {
        Rendering::SpriteSliceRule rule;
        const std::string edge = item.get("edge").asStringOr("");
        if (edge == "Bottom") rule.edge = Rendering::SpriteSliceEdge::Bottom;
        else if (edge == "Top") rule.edge = Rendering::SpriteSliceEdge::Top;
        else if (edge == "Remaining") rule.edge = Rendering::SpriteSliceEdge::Remaining;
        else return fail(error, context + " has invalid edge");
        rule.height = item.get("height").asInt(0);
        rule.levelDelta = item.get("levelDelta").asInt(0);
        const std::string anchor =
            item.get("sortAnchor").asStringOr("SliceBottom");
        if (anchor == "EntityPivot")
            rule.sortAnchor = Rendering::SpriteSortAnchor::EntityPivot;
        else if (anchor == "SliceBottom")
            rule.sortAnchor = Rendering::SpriteSortAnchor::SliceBottom;
        else return fail(error, context + " has invalid sortAnchor");
        rule.stableOrderOffset = static_cast<std::size_t>(
            std::max(item.get("stableOrderOffset").asInt(0), 0));
        const std::string transform = item.get("transform").asStringOr(
            "InheritEntityTransform");
        if (transform == "InheritEntityTransform")
            rule.visualTransformPolicy =
                Rendering::SpriteVisualTransformPolicy::InheritEntityTransform;
        else if (transform == "IgnoreEntityTransform")
            rule.visualTransformPolicy =
                Rendering::SpriteVisualTransformPolicy::IgnoreEntityTransform;
        else return fail(error, context + " has invalid transform");
        result.rules.push_back(rule);
    }
    return true;
}

bool readVisual(
    const Json& value,
    const AnimationAssets& assets,
    Rendering::EntityVisualDefinition& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject())
    {
        return fail(error, context + " must be an object");
    }
    Rendering::EntityAnimationDefinition animation;
    const auto idle = animationId(
        value.get("idleAnimation").asStringOr("None"));
    if (!idle)
    {
        return fail(error, context + " has invalid idleAnimation");
    }
    animation.idleAnimation = *idle;

    struct AssetTarget
    {
        const char* name;
        std::optional<Rendering::AlternateAnimationAsset>* target;
    };
    const std::array assetTargets{
        AssetTarget{"idleAsset", &animation.idleAsset},
        AssetTarget{"moving", &animation.moving},
        AssetTarget{"attacking", &animation.attacking},
        AssetTarget{"attackingSecondary", &animation.attackingSecondary},
        AssetTarget{"defending", &animation.defending},
    };
    for (const AssetTarget& target : assetTargets)
    {
        if (value.contains(target.name) &&
            !readAssetReference(
                value.get(target.name), assets, *target.target,
                error, context + "." + target.name))
        {
            return false;
        }
    }

    for (const Json& item : value.get("directionalAttacks").asArray())
    {
        const auto direction = facingDirection(
            item.get("direction").asStringOr(""));
        std::optional<Rendering::AlternateAnimationAsset> asset;
        if (!direction ||
            !readAssetReference(
                item.get("asset"), assets, asset, error,
                context + ".directionalAttacks.asset"))
        {
            return false;
        }
        animation.directionalAttacks.push_back(
            {*direction, std::move(asset),
             item.get("flipHorizontally").asBool(false)});
    }
    for (const Json& item : value.get("directionalDefences").asArray())
    {
        const auto direction = facingDirection(
            item.get("direction").asStringOr(""));
        std::optional<Rendering::AlternateAnimationAsset> asset;
        if (!direction ||
            !readAssetReference(
                item.get("asset"), assets, asset, error,
                context + ".directionalDefences.asset"))
        {
            return false;
        }
        animation.directionalDefences.push_back(
            {*direction, std::move(asset),
             item.get("flipHorizontally").asBool(false)});
    }
    for (const Json& item : value.get("pawnJobVariants").asArray())
    {
        const auto job = pawnJob(item.get("job").asStringOr(""));
        if (!job)
        {
            return fail(error, context + ".pawnJobVariants has invalid job");
        }
        Rendering::PawnJobAnimationSetAsset variant;
        variant.job = *job;
        if (!readAssetReference(
                item.get("idle"), assets, variant.idle, error,
                context + ".pawnJobVariants.idle"))
        {
            return false;
        }
        if (item.contains("moving") &&
            !readAssetReference(
                item.get("moving"), assets, variant.moving, error,
                context + ".pawnJobVariants.moving"))
        {
            return false;
        }
        if (item.contains("interacting") &&
            !readAssetReference(
                item.get("interacting"), assets, variant.interacting, error,
                context + ".pawnJobVariants.interacting"))
        {
            return false;
        }
        animation.pawnJobVariants.push_back(std::move(variant));
    }
    for (const Json& item : value.get("pawnCargoVariants").asArray())
    {
        const auto resource = resourceKind(
            item.get("resource").asStringOr(""));
        Rendering::PawnCargoAnimationAsset variant;
        if (!resource ||
            !readAssetReference(
                item.get("moving"), assets, variant.moving, error,
                context + ".pawnCargoVariants.moving"))
        {
            return false;
        }
        variant.resource = *resource;
        animation.pawnCargoVariants.push_back(std::move(variant));
    }
    const Json& strip = value.get("idleSpriteStrip");
    if (strip.isObject())
    {
        animation.idleSpriteStrip = Rendering::SpriteStripAnimationAsset{
            strip.get("frameStride").asInt(),
            strip.get("frameCount").asInt(),
            static_cast<float>(strip.get("secondsPerFrame").asDouble()),
        };
    }
    result.animation = std::move(animation);
    return readPartition(
        value.get("partition"), result.spritePartition, error,
        context + ".partition");
}

bool readLayout(
    const Json& value,
    UI::LayoutTransform& result,
    std::string& error,
    const std::string& context)
{
    return readVector2f(
               value.get("anchor"), result.anchor, error,
               context + ".anchor") &&
           readVector2f(
               value.get("pivot"), result.pivot, error,
               context + ".pivot") &&
           (result.scale = static_cast<float>(
                value.get("scale").asDouble(1.0)), true);
}

bool readUi(
    const Json& value,
    UI::EntityUiProfile& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject())
    {
        return fail(error, context + " must be an object");
    }
    result = {};
    for (const Json& item : value.get("progressBars").asArray())
    {
        const auto base = skinId(item.get("baseSkin").asStringOr(""));
        const auto fill = skinId(item.get("fillSkin").asStringOr(""));
        if (!base || !fill)
        {
            return fail(error, context + ".progressBars has invalid skin");
        }
        UI::WorldProgressBarElementProfile bar;
        bar.baseSkin = *base;
        bar.fillSkin = *fill;
        if (!readLayout(
                item.get("layout"), bar.layoutFromEntityPivot,
                error, context + ".progressBars.layout") ||
            !readVector2f(
                item.get("fillOffset"), bar.fillOffset,
                error, context + ".progressBars.fillOffset"))
        {
            return false;
        }
        bar.baseCenterRepeatCount = static_cast<std::size_t>(
            std::max(item.get("baseCenterRepeatCount").asInt(1), 0));
        bar.maximumFillWidth = static_cast<float>(
            item.get("maximumFillWidth").asDouble());
        result.progressBarElements.push_back(std::move(bar));
    }
    if (value.contains("placementCursor"))
    {
        const auto skin = skinId(
            value.get("placementCursor").asStringOr(""));
        if (!skin)
        {
            return fail(error, context + ".placementCursor has invalid skin");
        }
        result.placementCursor =
            UI::WorldPlacementCursorElementProfile{*skin};
    }
    const Json& palette = value.get("pawnToolPalette");
    if (palette.isObject())
    {
        UI::PawnToolPaletteProfile profile;
        if (!readRect(
                palette.get("selectionBounds"),
                profile.selectionBoundsFromEntityPivot,
                error,
                context + ".pawnToolPalette.selectionBounds"))
        {
            return false;
        }
        for (const Json& item : palette.get("slots").asArray())
        {
            const auto skin = skinId(item.get("skin").asStringOr(""));
            const auto job = pawnJob(item.get("job").asStringOr(""));
            UI::PawnToolSlotProfile slot;
            if (!skin || !job ||
                !readVector2f(
                    item.get("spriteOffset"),
                    slot.spriteOffsetFromEntityPivot,
                    error,
                    context + ".pawnToolPalette.slots.spriteOffset") ||
                !readRect(
                    item.get("clickableBounds"),
                    slot.clickableBoundsFromEntityPivot,
                    error,
                    context + ".pawnToolPalette.slots.clickableBounds"))
            {
                return false;
            }
            slot.skin = *skin;
            slot.job = *job;
            profile.slots.push_back(std::move(slot));
        }
        result.pawnToolPalette = std::move(profile);
    }
    const Json& menu = value.get("pawnBuildingMenu");
    if (menu.isObject())
    {
        UI::PawnBuildingMenuProfile profile;
        for (const Json& item : menu.get("choices").asArray())
        {
            const auto archetype = buildingArchetype(
                item.get("archetype").asStringOr(""));
            UI::PawnBuildingChoiceProfile choice;
            if (!archetype || !item.get("label").isString() ||
                !readRect(
                    item.get("clickableBounds"),
                    choice.clickableBoundsFromEntityPivot,
                    error,
                    context + ".pawnBuildingMenu.choices.clickableBounds"))
            {
                return false;
            }
            choice.archetype = *archetype;
            choice.label = item.get("label").asString();
            profile.choices.push_back(std::move(choice));
        }
        result.pawnBuildingMenu = std::move(profile);
    }
    return true;
}

std::optional<Presentation::HitReactionStyle> hitReaction(
    std::string_view value)
{
    using Style = Presentation::HitReactionStyle;
    static constexpr std::array values{
        std::pair{"None"sv, Style::None},
        std::pair{"TreeSway"sv, Style::TreeSway},
        std::pair{"SheepBounce"sv, Style::SheepBounce},
        std::pair{"GoldImpact"sv, Style::GoldImpact},
        std::pair{"CombatHit"sv, Style::CombatHit},
        std::pair{"AttackAction"sv, Style::AttackAction},
    };
    return enumValue(value, values);
}

bool readDepletedVisual(
    const Json& value,
    EntityKind kind,
    Rendering::DepletedResourceVisualDefinition& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject() || !value.get("identifier").isString() ||
        !value.get("texturePath").isString())
    {
        return fail(error, context + " is invalid");
    }
    result.kind = kind;
    result.tilesetUid = value.get("tilesetUid").asInt(-1);
    result.identifier = value.get("identifier").asString();
    result.texturePath = value.get("texturePath").asString();
    return readVector2i(
               value.get("frameSize"), result.frameSize,
               error, context + ".frameSize") &&
           readVector2f(
               value.get("pivotPixels"), result.pivotPixels,
               error, context + ".pivotPixels");
}

bool readDust(
    const Json& value,
    Rendering::DustEffectDefinition& result,
    std::string& error,
    const std::string& context)
{
    if (!value.isObject() || !value.get("identifier").isString() ||
        !value.get("texturePath").isString())
    {
        return fail(error, context + " is invalid");
    }
    result.tilesetUid = value.get("tilesetUid").asInt(-1);
    result.identifier = value.get("identifier").asString();
    result.texturePath = value.get("texturePath").asString();
    result.frameCount = value.get("frameCount").asInt(1);
    result.secondsPerFrame = static_cast<float>(
        value.get("secondsPerFrame").asDouble());
    return readVector2i(
               value.get("frameSize"), result.frameSize,
               error, context + ".frameSize") &&
           readVector2f(
               value.get("displaySize"), result.displaySize,
               error, context + ".displaySize") &&
           readVector2f(
               value.get("anchorPivot"), result.anchorPivot,
               error, context + ".anchorPivot");
}

bool readWorkerCatalog(
    const Json& value,
    Gameplay::ResourceWorkCatalog& result,
    std::string& error)
{
    if (!value.isObject())
    {
        return fail(error, "worker must be an object");
    }
    result.retryDelay = static_cast<float>(
        value.get("retryDelay").asDouble(0.5));
    result.targetRecheckDelay = static_cast<float>(
        value.get("targetRecheckDelay").asDouble(0.75));
    result.minimumRetargetSaving = static_cast<float>(
        value.get("minimumRetargetSaving").asDouble(512.0));
    result.retargetCostRatio = static_cast<float>(
        value.get("retargetCostRatio").asDouble(0.85));
    const Json& construction = value.get("constructionCycle");
    result.constructionCycle = {
        static_cast<float>(construction.get("interactionDuration").asDouble()),
        static_cast<float>(construction.get("impactTime").asDouble()),
        static_cast<float>(construction.get("recoveryDuration").asDouble()),
    };
    for (const Json& item : value.get("resourceStrategies").asArray())
    {
        const auto job = pawnJob(item.get("job").asStringOr(""));
        const auto resource = resourceKind(
            item.get("resource").asStringOr(""));
        if (!job || !resource)
        {
            return fail(error, "worker resource strategy has invalid enum");
        }
        result.set({
            *job,
            *resource,
            static_cast<float>(item.get("acquisitionRadius").asDouble()),
            static_cast<float>(item.get("interactionDuration").asDouble()),
            static_cast<float>(item.get("recoveryDuration").asDouble()),
            static_cast<float>(item.get("impactTime").asDouble()),
            static_cast<float>(item.get("damagePerHit").asDouble()),
        });
    }
    return true;
}
}

namespace Content
{
bool GameCatalogLoader::load(
    const std::filesystem::path& projectRoot,
    GameCatalog& outCatalog,
    std::string& outError) const
{
    outCatalog = {};
    outError.clear();
    SimpleJson::Value root;
    const std::filesystem::path path =
        projectRoot / "Assets/Data/game_catalog.json";
    if (!SimpleJson::parseFile(path, root, outError))
    {
        outError = "[GameCatalog] " + outError;
        return false;
    }
    if (!root.isObject() || root.get("schemaVersion").asInt() != 1)
    {
        return fail(outError, "unsupported or missing schemaVersion");
    }

    if (!root.get("animationAssets").isObject() ||
        !root.get("entities").isArray() ||
        !root.get("factionTextureRules").isArray() ||
        !root.get("effects").isObject())
    {
        return fail(outError, "catalog has missing or invalid root sections");
    }

    AnimationAssets assets;
    for (const auto& pair : root.get("animationAssets").asObject())
    {
        Rendering::AlternateAnimationAsset asset;
        if (!readAnimationAsset(
                pair.second, asset, outError,
                "animationAssets." + pair.first))
        {
            return false;
        }
        assets.emplace(pair.first, std::move(asset));
    }

    std::array<bool, static_cast<std::size_t>(EntityKind::Count)> defined{};
    for (const Json& item : root.get("entities").asArray())
    {
        const std::string kindName = item.get("kind").asStringOr("");
        const auto kind = entityKind(kindName);
        if (!kind || *kind == EntityKind::Unknown)
        {
            return fail(outError, "entities contains unknown kind " + kindName);
        }
        const std::size_t index = static_cast<std::size_t>(*kind);
        if (defined[index])
        {
            return fail(outError, "duplicate entity definition " + kindName);
        }
        defined[index] = true;
        EntityDefinition& definition = outCatalog.entity(*kind);
        definition.assembly = {};
        definition.assembly.kind = *kind;
        if (!readAssembly(
                item.get("assembly"), definition.assembly,
                outError, "entities." + kindName + ".assembly") ||
            !readVisual(
                item.get("visual"), assets, definition.visual,
                outError, "entities." + kindName + ".visual"))
        {
            return false;
        }
        if (item.contains("ui") &&
            !readUi(
                item.get("ui"), definition.ui,
                outError, "entities." + kindName + ".ui"))
        {
            return false;
        }
        if (item.contains("depletedVisual"))
        {
            Rendering::DepletedResourceVisualDefinition depleted;
            if (!readDepletedVisual(
                    item.get("depletedVisual"), *kind, depleted,
                    outError,
                    "entities." + kindName + ".depletedVisual"))
            {
                return false;
            }
            definition.depletedVisual = std::move(depleted);
        }
        if (item.contains("hitReaction"))
        {
            const auto style = hitReaction(
                item.get("hitReaction").asStringOr(""));
            if (!style)
            {
                return fail(
                    outError,
                    "entities." + kindName + " has invalid hitReaction");
            }
            definition.hitReaction = *style;
        }
    }

    for (std::size_t index = 1; index < defined.size(); ++index)
    {
        if (!defined[index])
        {
            return fail(
                outError,
                "missing entity definition for EntityKind index " +
                    std::to_string(index));
        }
    }

    if (!readWorkerCatalog(
            root.get("worker"), outCatalog.resourceWork, outError))
    {
        return false;
    }
    if (!outCatalog.resourceWork.find(PawnJob::Lumberjack) ||
        !outCatalog.resourceWork.find(PawnJob::Butcher) ||
        !outCatalog.resourceWork.find(PawnJob::Miner))
    {
        return fail(outError, "worker strategies must define all resource jobs");
    }

    for (const Json& item : root.get("factionTextureRules").asArray())
    {
        const auto color = playerColorFromInt(item.get("color").asInt(-1));
        if (!color || !item.get("source").isString() ||
            !item.get("replacement").isString())
        {
            return fail(outError, "invalid factionTextureRules entry");
        }
        outCatalog.factionTextureRules.push_back({
            *color,
            item.get("source").asString(),
            item.get("replacement").asString(),
        });
    }

    const Json& effects = root.get("effects");
    if (!readDust(
            effects.get("mainDust"), outCatalog.effects.mainDust,
            outError, "effects.mainDust") ||
        !readDust(
            effects.get("overlayDust"), outCatalog.effects.overlayDust,
            outError, "effects.overlayDust"))
    {
        return false;
    }
    outCatalog.effects.deathEffectDuration = static_cast<float>(
        effects.get("deathEffectDuration").asDouble(1.0));
    outCatalog.effects.dyingUnitFadeTime = static_cast<float>(
        effects.get("dyingUnitFadeTime").asDouble(0.6));
    std::optional<Rendering::AlternateAnimationAsset> arrow;
    if (!readVector2f(
            effects.get("dustOverlayOffset"),
            outCatalog.effects.dustOverlayOffset,
            outError,
            "effects.dustOverlayOffset") ||
        !readAssetReference(
            effects.get("arrowAsset"),
            assets,
            arrow,
            outError,
            "effects.arrowAsset"))
    {
        return false;
    }
    outCatalog.effects.arrow = std::move(*arrow);

    return true;
}
}

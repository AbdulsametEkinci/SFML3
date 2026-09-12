#pragma once

#include <SFML/System/Vector2.hpp>

#include <string>
#include <vector>

namespace Rendering
{
enum class AsepriteAnimationId
{
    None,
    WarriorIdle,
    WarriorRun,
    WarriorAttack1,
    WarriorAttack2,
    LancerIdle,
    LancerRun,
    LancerUpAttack,
    LancerUpRightAttack,
    LancerRightAttack,
    LancerDownRightAttack,
    LancerDownAttack,
    ArcherIdle,
    ArcherRun,
    ArcherShoot,
    ArcherArrow,
    PawnIdle,
    PawnIdleHammer,
    PawnRunHammer,
    PawnInteractHammer,
    PawnIdleAxe,
    PawnRunAxe,
    PawnInteractAxe,
    PawnIdleKnife,
    PawnRunKnife,
    PawnInteractKnife,
    PawnIdlePickaxe,
    PawnRunPickaxe,
    PawnInteractPickaxe,
    PawnRunWood,
    PawnRunMeat,
    PawnRunGold,
    SheepIdle,
    Tree1,
    Tree2,
    Tree3,
    Tree4,
    Bush1,
    Bush2,
    Bush3,
    Bush4,
    WaterFoam,
    GoldHighlight,
    GoldStone1Highlight,
    GoldStone2Highlight,
    GoldStone3Highlight,
    GoldStone4Highlight,
    GoldStone5Highlight,
    GoldStone6Highlight,
};

struct AsepriteAnimationMetadata
{
    std::string exportPath;
    sf::Vector2i exportSize;
    int frameWidth = 0;
    int frameHeight = 0;
    int frameCount = 1;
    std::vector<float> frameDurations;
};

// Validates runtime PNG sheets against their authored Aseprite tags.
[[nodiscard]] bool validateAsepriteAnimationAssets();
[[nodiscard]] const AsepriteAnimationMetadata* asepriteAnimationMetadata(
    AsepriteAnimationId id);
}

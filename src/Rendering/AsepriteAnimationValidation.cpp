#include "AsepriteAnimationValidation.hpp"

#include <SFML/Graphics/Image.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr std::uint16_t fileMagic = 0xA5E0;
constexpr std::uint16_t frameMagic = 0xF1FA;
constexpr std::uint16_t tagsChunkType = 0x2018;
constexpr std::size_t fileHeaderSize = 128;
constexpr std::size_t frameHeaderSize = 16;

struct TagMetadata
{
    std::string name;
    std::uint16_t fromFrame = 0;
    std::uint16_t toFrame = 0;
    std::uint8_t direction = 0;
};

struct FileMetadata
{
    std::vector<std::uint16_t> frameDurationsMs;
    std::vector<TagMetadata> tags;
};

struct AnimationExpectation
{
    Rendering::AsepriteAnimationId id =
        Rendering::AsepriteAnimationId::None;
    const char* label = "";
    const char* sourcePath = "";
    const char* tagName = "";
    std::uint16_t tagFromFrame = 0;
    const char* exportPath = "";
    unsigned int frameWidth = 0;
    unsigned int frameHeight = 0;
};

std::map<Rendering::AsepriteAnimationId,
         Rendering::AsepriteAnimationMetadata>
    resolvedAnimations;

bool readU8(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset,
    std::uint8_t& result)
{
    if (offset >= bytes.size())
    {
        return false;
    }
    result = bytes[offset];
    return true;
}

bool readU16(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset,
    std::uint16_t& result)
{
    if (offset > bytes.size() || bytes.size() - offset < 2)
    {
        return false;
    }
    result = static_cast<std::uint16_t>(
        bytes[offset] |
        static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
    return true;
}

bool readU32(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset,
    std::uint32_t& result)
{
    if (offset > bytes.size() || bytes.size() - offset < 4)
    {
        return false;
    }
    result = static_cast<std::uint32_t>(bytes[offset]) |
             static_cast<std::uint32_t>(bytes[offset + 1]) << 8 |
             static_cast<std::uint32_t>(bytes[offset + 2]) << 16 |
             static_cast<std::uint32_t>(bytes[offset + 3]) << 24;
    return true;
}

bool readString(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset,
    std::size_t limit,
    std::string& result,
    std::size_t& nextOffset)
{
    std::uint16_t length = 0;
    if (!readU16(bytes, offset, length) ||
        offset + 2 > limit ||
        static_cast<std::size_t>(length) > limit - (offset + 2))
    {
        return false;
    }
    result.assign(
        reinterpret_cast<const char*>(bytes.data() + offset + 2),
        length);
    nextOffset = offset + 2 + length;
    return true;
}

bool readTags(
    const std::vector<std::uint8_t>& bytes,
    std::size_t dataOffset,
    std::size_t chunkEnd,
    std::vector<TagMetadata>& outTags)
{
    std::uint16_t tagCount = 0;
    if (!readU16(bytes, dataOffset, tagCount) ||
        dataOffset + 10 > chunkEnd)
    {
        return false;
    }

    std::size_t cursor = dataOffset + 10;
    for (std::uint16_t index = 0; index < tagCount; ++index)
    {
        // Fixed tag data is 17 bytes, followed by a length-prefixed name.
        if (cursor > chunkEnd || chunkEnd - cursor < 19)
        {
            return false;
        }

        TagMetadata tag;
        if (!readU16(bytes, cursor, tag.fromFrame) ||
            !readU16(bytes, cursor + 2, tag.toFrame) ||
            !readU8(bytes, cursor + 4, tag.direction))
        {
            return false;
        }

        std::size_t nextOffset = 0;
        if (!readString(
                bytes,
                cursor + 17,
                chunkEnd,
                tag.name,
                nextOffset))
        {
            return false;
        }
        outTags.push_back(std::move(tag));
        cursor = nextOffset;
    }
    return true;
}

bool loadMetadata(
    const std::filesystem::path& path,
    FileMetadata& outMetadata,
    std::string& outError)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        outError = "file could not be opened";
        return false;
    }
    const std::vector<std::uint8_t> bytes{
        std::istreambuf_iterator<char>(stream),
        std::istreambuf_iterator<char>(),
    };
    if (bytes.size() < fileHeaderSize)
    {
        outError = "header is truncated";
        return false;
    }

    std::uint32_t declaredSize = 0;
    std::uint16_t magic = 0;
    std::uint16_t frameCount = 0;
    std::uint16_t defaultDurationMs = 0;
    if (!readU32(bytes, 0, declaredSize) ||
        !readU16(bytes, 4, magic) ||
        !readU16(bytes, 6, frameCount) ||
        !readU16(bytes, 16, defaultDurationMs))
    {
        outError = "header fields are truncated";
        return false;
    }
    if (magic != fileMagic || declaredSize != bytes.size())
    {
        outError = "invalid file header";
        return false;
    }

    outMetadata = {};
    outMetadata.frameDurationsMs.reserve(frameCount);
    std::size_t frameOffset = fileHeaderSize;
    for (std::uint16_t frame = 0; frame < frameCount; ++frame)
    {
        std::uint32_t size = 0;
        std::uint16_t magicValue = 0;
        std::uint16_t oldChunkCount = 0;
        std::uint16_t durationMs = 0;
        std::uint32_t newChunkCount = 0;
        if (!readU32(bytes, frameOffset, size) ||
            !readU16(bytes, frameOffset + 4, magicValue) ||
            !readU16(bytes, frameOffset + 6, oldChunkCount) ||
            !readU16(bytes, frameOffset + 8, durationMs) ||
            !readU32(bytes, frameOffset + 12, newChunkCount) ||
            magicValue != frameMagic || size < frameHeaderSize ||
            frameOffset > bytes.size() || size > bytes.size() - frameOffset)
        {
            outError = "invalid frame header";
            return false;
        }
        outMetadata.frameDurationsMs.push_back(
            durationMs > 0 ? durationMs : defaultDurationMs);

        const std::uint32_t chunkCount =
            newChunkCount != 0 ? newChunkCount : oldChunkCount;
        const std::size_t frameEnd = frameOffset + size;
        std::size_t chunkOffset = frameOffset + frameHeaderSize;
        for (std::uint32_t chunk = 0; chunk < chunkCount; ++chunk)
        {
            std::uint32_t chunkSize = 0;
            std::uint16_t chunkType = 0;
            if (!readU32(bytes, chunkOffset, chunkSize) ||
                !readU16(bytes, chunkOffset + 4, chunkType) ||
                chunkSize < 6 || chunkOffset > frameEnd ||
                chunkSize > frameEnd - chunkOffset)
            {
                outError = "invalid chunk header";
                return false;
            }
            const std::size_t chunkEnd = chunkOffset + chunkSize;
            if (chunkType == tagsChunkType &&
                !readTags(
                    bytes,
                    chunkOffset + 6,
                    chunkEnd,
                    outMetadata.tags))
            {
                outError = "invalid frame tags chunk";
                return false;
            }
            chunkOffset = chunkEnd;
        }
        frameOffset = frameEnd;
    }
    return true;
}

const TagMetadata* findTag(
    const FileMetadata& metadata,
    const AnimationExpectation& expectation,
    std::uint16_t frameCount)
{
    for (const TagMetadata& tag : metadata.tags)
    {
        const std::uint16_t tagFrameCount =
            tag.toFrame >= tag.fromFrame
                ? static_cast<std::uint16_t>(
                      tag.toFrame - tag.fromFrame + 1)
                : 0;
        if (tag.name == expectation.tagName &&
            tag.fromFrame == expectation.tagFromFrame &&
            tagFrameCount == frameCount)
        {
            return &tag;
        }
    }
    return nullptr;
}

const std::vector<AnimationExpectation>& expectations()
{
    using E = AnimationExpectation;
    using Id = Rendering::AsepriteAnimationId;
    static const char* warriorSource =
        "Assets/Units/Units (aseprite in Blue only)/Warrior.aseprite";
    static const char* lancerSource =
        "Assets/Units/Units (aseprite in Blue only)/Lancer.aseprite";
    static const char* archerSource =
        "Assets/Units/Units (aseprite in Blue only)/Archer.aseprite";
    static const char* pawnSource =
        "Assets/Units/Units (aseprite in Blue only)/Pawn.aseprite";
    static const std::vector<E> result{
        {Id::WarriorIdle, "Warrior Idle", warriorSource, "Idle", 0,
         "Assets/Units/Blue_Units/Warrior/Warrior_Idle.png",
         192, 192},
        {Id::WarriorRun, "Warrior Run", warriorSource, "Run", 8,
         "Assets/Units/Blue_Units/Warrior/Warrior_Run.png",
         192, 192},
        {Id::WarriorAttack1, "Warrior Attack 1", warriorSource,
         "Attack 1", 14,
         "Assets/Units/Blue_Units/Warrior/Warrior_Attack1.png",
         192, 192},
        {Id::WarriorAttack2, "Warrior Attack 2", warriorSource,
         "Attack 2", 18,
         "Assets/Units/Blue_Units/Warrior/Warrior_Attack2.png",
         192, 192},
        {Id::LancerIdle, "Lancer Idle", lancerSource, "Idle", 0,
         "Assets/Units/Blue_Units/Lancer/Lancer_Idle.png",
         320, 320},
        {Id::LancerRun, "Lancer Run", lancerSource, "Run", 12,
         "Assets/Units/Blue_Units/Lancer/Lancer_Run.png",
         320, 320},
        {Id::LancerUpAttack, "Lancer Up Attack", lancerSource,
         "Attack", 24,
         "Assets/Units/Blue_Units/Lancer/Lancer_Up_Attack.png",
         320, 320},
        {Id::LancerUpRightAttack, "Lancer Up Right Attack", lancerSource,
         "Attack", 33,
         "Assets/Units/Blue_Units/Lancer/Lancer_UpRight_Attack.png",
         320, 320},
        {Id::LancerRightAttack, "Lancer Right Attack", lancerSource,
         "Attack", 42,
         "Assets/Units/Blue_Units/Lancer/Lancer_Right_Attack.png",
         320, 320},
        {Id::LancerDownRightAttack, "Lancer Down Right Attack",
         lancerSource, "Attack", 51,
         "Assets/Units/Blue_Units/Lancer/Lancer_DownRight_Attack.png",
         320, 320},
        {Id::LancerDownAttack, "Lancer Down Attack", lancerSource,
         "Attack", 60,
         "Assets/Units/Blue_Units/Lancer/Lancer_Down_Attack.png",
         320, 320},
        {Id::ArcherIdle, "Archer Idle", archerSource, "Idle", 0,
         "Assets/Units/Blue Units/Archer/Archer_Idle.png",
         192, 192},
        {Id::ArcherRun, "Archer Run", archerSource, "Run ", 6,
         "Assets/Units/Blue Units/Archer/Archer_Run.png",
         192, 192},
        {Id::ArcherShoot, "Archer Shoot", archerSource, "Shoot", 10,
         "Assets/Units/Blue Units/Archer/Archer_Shoot.png",
         192, 192},
        {Id::ArcherArrow, "Archer Arrow", archerSource, "Arrow", 18,
         "Assets/Units/Blue Units/Archer/Arrow.png",
         64, 64},
        {Id::PawnIdle, "Pawn Idle", pawnSource, "Idle", 0,
         "Assets/Units/Blue Units/Pawn/Pawn_Idle.png",
         192, 192},
        {Id::PawnIdleHammer, "Pawn Idle Hammer", pawnSource,
         "Idle Hammer", 32,
         "Assets/Units/Blue Units/Pawn/Pawn_Idle Hammer.png",
         192, 192},
        {Id::PawnRunHammer, "Pawn Run Hammer", pawnSource,
         "Run Hammer", 88,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Hammer.png",
         192, 192},
        {Id::PawnInteractHammer, "Pawn Interact Hammer", pawnSource,
         "Interact Hammer", 112,
         "Assets/Units/Blue Units/Pawn/Pawn_Interact Hammer.png",
         192, 192},
        {Id::PawnIdleAxe, "Pawn Idle Axe", pawnSource, "Idle Axe", 40,
         "Assets/Units/Blue Units/Pawn/Pawn_Idle Axe.png",
         192, 192},
        {Id::PawnRunAxe, "Pawn Run Axe", pawnSource, "Run Axe", 94,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Axe.png",
         192, 192},
        {Id::PawnInteractAxe, "Pawn Interact Axe", pawnSource,
         "Interact Axe", 115,
         "Assets/Units/Blue Units/Pawn/Pawn_Interact Axe.png",
         192, 192},
        {Id::PawnIdleKnife, "Pawn Idle Knife", pawnSource,
         "Idle Knife", 48,
         "Assets/Units/Blue Units/Pawn/Pawn_Idle Knife.png",
         192, 192},
        {Id::PawnRunKnife, "Pawn Run Knife", pawnSource,
         "Run Knife", 100,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Knife.png",
         192, 192},
        {Id::PawnInteractKnife, "Pawn Interact Knife", pawnSource,
         "Interact Knife", 121,
         "Assets/Units/Blue Units/Pawn/Pawn_Interact Knife.png",
         192, 192},
        {Id::PawnIdlePickaxe, "Pawn Idle Pickaxe", pawnSource,
         "Idle Pickaxe", 56,
         "Assets/Units/Blue Units/Pawn/Pawn_Idle Pickaxe.png",
         192, 192},
        {Id::PawnRunPickaxe, "Pawn Run Pickaxe", pawnSource,
         "Run Pickaxe", 106,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Pickaxe.png",
         192, 192},
        {Id::PawnInteractPickaxe, "Pawn Interact Pickaxe", pawnSource,
         "Interact Pickaxe", 125,
         "Assets/Units/Blue Units/Pawn/Pawn_Interact Pickaxe.png",
         192, 192},
        {Id::PawnRunWood, "Pawn Run Wood", pawnSource, "Run Wood", 70,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Wood.png",
         192, 192},
        {Id::PawnRunMeat, "Pawn Run Meat", pawnSource, "Run Meat", 76,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Meat.png",
         192, 192},
        {Id::PawnRunGold, "Pawn Run Gold", pawnSource, "Run Gold", 82,
         "Assets/Units/Blue Units/Pawn/Pawn_Run Gold.png",
         192, 192},
        {Id::SheepIdle, "Sheep Idle",
         "Assets/Decorations/Sheep/Sheep.aseprite",
         "Idle", 0, "Assets/Decorations/Sheep/Sheep_Idle.png",
         128, 128},
        {Id::Tree1, "Tree 1", "Assets/Decorations/Trees/Trees.aseprite",
         "Tree 1", 0, "Assets/Decorations/Trees/Tree1.png",
         192, 256},
        {Id::Tree2, "Tree 2", "Assets/Decorations/Trees/Trees.aseprite",
         "Tree 2", 8, "Assets/Decorations/Trees/Tree2.png",
         192, 256},
        {Id::Tree3, "Tree 3", "Assets/Decorations/Trees/Trees.aseprite",
         "Tree 3", 16, "Assets/Decorations/Trees/Tree3.png",
         192, 192},
        {Id::Tree4, "Tree 4", "Assets/Decorations/Trees/Trees.aseprite",
         "Tree 4", 24, "Assets/Decorations/Trees/Tree4.png",
         192, 192},
        {Id::Bush1, "Bush 1", "Assets/Decorations/Bushes/Bushes.aseprite",
         "Bush 1", 0, "Assets/Decorations/Bushes/Bushe1.png",
         128, 128},
        {Id::Bush2, "Bush 2", "Assets/Decorations/Bushes/Bushes.aseprite",
         "Bush 2", 8, "Assets/Decorations/Bushes/Bushe2.png",
         128, 128},
        {Id::Bush3, "Bush 3", "Assets/Decorations/Bushes/Bushes.aseprite",
         "Bush 3", 16, "Assets/Decorations/Bushes/Bushe3.png",
         128, 128},
        {Id::Bush4, "Bush 4", "Assets/Decorations/Bushes/Bushes.aseprite",
         "Bush 4", 24, "Assets/Decorations/Bushes/Bushe4.png",
         128, 128},
        {Id::WaterFoam, "Water Foam", "Assets/Terrain/Water Foam.aseprite",
         "New version", 0, "Assets/Terrain/Water Foam.png",
         192, 192},
        {Id::GoldHighlight, "Gold Highlight",
         "Assets/Resources/Gold/Gold Resource/Gold Resource.aseprite",
         "Highlight", 1,
         "Assets/Resources/Gold/Gold Resource/"
         "Gold_Resource_Highlight.png",
         128, 128},
        {Id::GoldStone1Highlight, "Gold Stone 1 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 1,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 1_Highlight.png",
         128, 128},
        {Id::GoldStone2Highlight, "Gold Stone 2 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 8,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 2_Highlight.png",
         128, 128},
        {Id::GoldStone3Highlight, "Gold Stone 3 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 15,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 3_Highlight.png",
         128, 128},
        {Id::GoldStone4Highlight, "Gold Stone 4 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 22,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 4_Highlight.png",
         128, 128},
        {Id::GoldStone5Highlight, "Gold Stone 5 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 29,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 5_Highlight.png",
         128, 128},
        {Id::GoldStone6Highlight, "Gold Stone 6 Highlight",
         "Assets/Resources/Gold/Gold Stones/Gold Stones.aseprite",
         "Highlight", 36,
         "Assets/Resources/Gold/Gold Stones/"
         "Gold Stone 6_Highlight.png",
         128, 128},
    };
    return result;
}

bool validate(
    const AnimationExpectation& expectation,
    const FileMetadata& metadata)
{
    sf::Image image;
    if (!image.loadFromFile(
            std::filesystem::path(expectation.exportPath)))
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": exported PNG could not be opened\n";
        return false;
    }
    const sf::Vector2u imageSize = image.getSize();
    if (expectation.frameWidth == 0 ||
        imageSize.y != expectation.frameHeight ||
        imageSize.x % expectation.frameWidth != 0)
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": PNG dimensions do not match its frame geometry\n";
        return false;
    }
    const std::uint16_t exportedFrameCount =
        static_cast<std::uint16_t>(imageSize.x / expectation.frameWidth);
    if (exportedFrameCount == 0)
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": exported PNG has no frames\n";
        return false;
    }

    const TagMetadata* tag = findTag(
        metadata,
        expectation,
        exportedFrameCount);
    if (!tag)
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": tag not found; available tags:";
        for (const TagMetadata& available : metadata.tags)
        {
            std::cerr << " [" << available.name << " "
                      << available.fromFrame << "-"
                      << available.toFrame << "]";
        }
        std::cerr << "\n";
        return false;
    }
    if (tag->direction != 0 || tag->toFrame < tag->fromFrame)
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": tag must be a forward animation\n";
        return false;
    }

    if (tag->toFrame >= metadata.frameDurationsMs.size())
    {
        std::cerr << "[AsepriteValidation] " << expectation.label
                  << ": frame range differs from runtime\n";
        return false;
    }

    std::vector<float> authoredDurations;
    authoredDurations.reserve(exportedFrameCount);
    for (std::uint16_t frame = tag->fromFrame;
         frame <= tag->toFrame;
         ++frame)
    {
        authoredDurations.push_back(
            static_cast<float>(metadata.frameDurationsMs[frame]) /
            1000.0f);
    }

    resolvedAnimations[expectation.id] = {
        expectation.exportPath,
        {
            static_cast<int>(imageSize.x),
            static_cast<int>(imageSize.y),
        },
        static_cast<int>(expectation.frameWidth),
        static_cast<int>(expectation.frameHeight),
        static_cast<int>(exportedFrameCount),
        std::move(authoredDurations),
    };
    return true;
}
}

namespace Rendering
{
bool validateAsepriteAnimationAssets()
{
    resolvedAnimations.clear();
    std::map<std::string, FileMetadata> metadataByPath;
    bool valid = true;
    for (const AnimationExpectation& expectation : expectations())
    {
        auto found = metadataByPath.find(expectation.sourcePath);
        if (found == metadataByPath.end())
        {
            FileMetadata metadata;
            std::string error;
            if (!loadMetadata(
                    std::filesystem::path(expectation.sourcePath),
                    metadata,
                    error))
            {
                std::cerr << "[AsepriteValidation] "
                          << expectation.sourcePath << ": "
                          << error << "\n";
                valid = false;
                continue;
            }
            found = metadataByPath.emplace(
                expectation.sourcePath,
                std::move(metadata)).first;
        }
        valid = validate(expectation, found->second) && valid;
    }

    if (valid)
    {
        std::cout << "[AsepriteValidation] clips="
                  << expectations().size() << " sources="
                  << metadataByPath.size() << "\n";
    }
    else
    {
        resolvedAnimations.clear();
    }
    return valid;
}

const AsepriteAnimationMetadata* asepriteAnimationMetadata(
    AsepriteAnimationId id)
{
    const auto found = resolvedAnimations.find(id);
    return found != resolvedAnimations.end() ? &found->second : nullptr;
}
}

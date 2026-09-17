#include "ArmyRosterHud.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace UI
{
namespace
{
constexpr float sourceAvatarSize = 256.0f;
constexpr float avatarScale = 0.25f;
constexpr float avatarSize = sourceAvatarSize * avatarScale;
constexpr float avatarGap = 8.0f;
constexpr float rowGap = 6.0f;
constexpr float topPadding = 16.0f;
constexpr float horizontalReserve = 192.0f;
constexpr auto doubleClickWindow = std::chrono::milliseconds(300);
}

ArmyRosterHud::AvatarChild::AvatarChild(ArmyRosterItemModel value)
    : model(value),
      visual{
          ArmyRosterHud::avatarSkin(value.kind),
          {{}, {0.5f, 0.0f}, avatarScale},
          sf::Color::White,
      }
{
}

SkinId ArmyRosterHud::avatarSkin(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Warrior:
        return SkinId::WarriorAvatar;
    case EntityKind::Lancer:
        return SkinId::LancerAvatar;
    case EntityKind::Archer:
        return SkinId::ArcherAvatar;
    default:
        return SkinId::WarriorAvatar;
    }
}

bool ArmyRosterHud::initialize(UiAssets& assets)
{
    m_initialized = false;
    if (!assets.loadSprite(SkinId::WarriorAvatar) ||
        !assets.loadSprite(SkinId::LancerAvatar) ||
        !assets.loadSprite(SkinId::ArcherAvatar))
    {
        std::cerr << "[ArmyRosterHud] Required avatar is missing\n";
        return false;
    }
    m_initialized = true;
    return true;
}

void ArmyRosterHud::setModel(std::vector<ArmyRosterItemModel> model)
{
    std::stable_sort(
        model.begin(),
        model.end(),
        [](const ArmyRosterItemModel& left, const ArmyRosterItemModel& right)
        {
            const auto rank = [](EntityKind kind)
            {
                switch (kind)
                {
                case EntityKind::Warrior:
                    return 0;
                case EntityKind::Lancer:
                    return 1;
                case EntityKind::Archer:
                    return 2;
                default:
                    return 3;
                }
            };
            const int leftRank = rank(left.kind);
            const int rightRank = rank(right.kind);
            return leftRank != rightRank
                       ? leftRank < rightRank
                       : left.entity.value < right.entity.value;
        });

    const bool identitiesChanged =
        model.size() != m_children.size() ||
        !std::equal(
            model.begin(),
            model.end(),
            m_children.begin(),
            [](const ArmyRosterItemModel& value, const AvatarChild& child)
            {
                return value.entity == child.model.entity &&
                       value.kind == child.model.kind;
            });
    if (identitiesChanged)
    {
        m_children.clear();
        m_children.reserve(model.size());
        for (const ArmyRosterItemModel& item : model)
        {
            m_children.emplace_back(item);
        }
    }
    else
    {
        for (std::size_t index = 0; index < model.size(); ++index)
        {
            m_children[index].model.selected = model[index].selected;
        }
    }
    updateLayout();
}

void ArmyRosterHud::place(sf::Vector2f topLeft, sf::Vector2f size)
{
    m_viewTopLeft = topLeft;
    if (size.x > 0.0f && size.y > 0.0f)
    {
        m_viewSize = size;
    }
    updateLayout();
}

void ArmyRosterHud::updateLayout()
{
    if (m_children.empty())
    {
        return;
    }
    const float usableWidth = std::max(
        avatarSize,
        m_viewSize.x - horizontalReserve);
    const std::size_t maximumColumns = std::max<std::size_t>(
        1,
        static_cast<std::size_t>(
            std::floor((usableWidth + avatarGap) /
                       (avatarSize + avatarGap))));
    const std::size_t columns = std::min(maximumColumns, m_children.size());
    const float rowWidth =
        static_cast<float>(columns) * avatarSize +
        static_cast<float>(columns - 1) * avatarGap;
    const float firstCenterX =
        m_viewTopLeft.x + (m_viewSize.x - rowWidth) * 0.5f +
        avatarSize * 0.5f;

    for (std::size_t index = 0; index < m_children.size(); ++index)
    {
        const std::size_t row = index / maximumColumns;
        const std::size_t column = index % maximumColumns;
        AvatarChild& child = m_children[index];
        child.visual.layout.anchor = {
            firstCenterX + static_cast<float>(column) *
                               (avatarSize + avatarGap),
            m_viewTopLeft.y + topPadding +
                static_cast<float>(row) * (avatarSize + rowGap),
        };
        child.button.setBounds(resolveRect(
            child.visual.layout,
            {sourceAvatarSize, sourceAvatarSize}));
    }
}

void ArmyRosterHud::updatePointer(sf::Vector2f point)
{
    for (AvatarChild& child : m_children)
    {
        child.button.updatePointer(point);
    }
}

bool ArmyRosterHud::pointerPressed(sf::Vector2f point)
{
    for (AvatarChild& child : m_children)
    {
        if (child.button.pointerPressed(point))
        {
            return true;
        }
    }
    return false;
}

ArmyRosterHudAction ArmyRosterHud::pointerReleased(
    sf::Vector2f point,
    bool additive)
{
    for (AvatarChild& child : m_children)
    {
        const ButtonReleaseResult released =
            child.button.pointerReleased(point);
        if (!released.consumed)
        {
            continue;
        }
        if (!released.activated)
        {
            return {true, {}};
        }

        const auto now = std::chrono::steady_clock::now();
        const bool doubleClick =
            m_lastReleased == child.model.entity &&
            now - m_lastReleaseTime <= doubleClickWindow;
        m_lastReleased = child.model.entity;
        m_lastReleaseTime = now;
        return {
            true,
            {child.model.entity, additive, doubleClick},
        };
    }
    return {};
}

bool ArmyRosterHud::isPointerInteractive() const
{
    return std::any_of(
        m_children.begin(),
        m_children.end(),
        [](const AvatarChild& child)
        {
            return child.button.isHovered() || child.button.isPressed();
        });
}

void ArmyRosterHud::draw(
    sf::RenderTarget& target,
    const UiAssets& assets) const
{
    if (!m_initialized)
    {
        return;
    }
    for (const AvatarChild& child : m_children)
    {
        const SpriteAssetView asset = assets.sprite(child.visual.skin);
        if (!asset)
        {
            continue;
        }
        SpriteWidget visual = child.visual;
        visual.tint = child.model.selected
                          ? m_selectedColors.color(child.button.state())
                          : m_buttonColors.color(child.button.state());
        m_spriteRenderer.draw(
            target,
            *asset.texture,
            *asset.skin,
            visual);
    }
}
}

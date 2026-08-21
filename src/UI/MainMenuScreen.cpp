#include "MainMenuScreen.hpp"

#include "MainMenuProfile.hpp"

#include <filesystem>
#include <iostream>

namespace UI
{
bool MainMenuScreen::initialize(
    UiAssets& assets)
{
    m_initialized = false;
    const MainMenuProfile& profile = mainMenuProfile();

    if (!assets.loadNineSlice(profile.background.skin))
    {
        std::cerr << "[MainMenuScreen] Background skin is missing\n";
        return false;
    }

    const auto loadThreeSlice = [&assets](SkinId id)
    {
        return assets.loadThreeSlice(id);
    };
    if (!loadThreeSlice(profile.headerRibbon.skin))
    {
        std::cerr << "[MainMenuScreen] Header skin is missing\n";
        return false;
    }
    for (const HorizontalThreeSliceWidget& row : profile.swordRows)
    {
        if (!loadThreeSlice(row.skin))
        {
            std::cerr << "[MainMenuScreen] Sword skin is missing\n";
            return false;
        }
    }

    const auto configureUtilityButton =
        [&assets](
            Button& button,
            const MainMenuUtilityButtonProfile& buttonProfile)
    {
        if (!assets.loadSprite(buttonProfile.slotSkin) ||
            !assets.loadSprite(buttonProfile.iconSkin))
        {
            return false;
        }

        const SpriteAssetView icon =
            assets.sprite(buttonProfile.iconSkin);
        const SpriteSkin* iconSkin = icon.skin;
        if (!iconSkin)
        {
            return false;
        }
        button.setBounds(resolveRect(
            buttonProfile.layout,
            {
                static_cast<float>(iconSkin->sourceRect.size.x),
                static_cast<float>(iconSkin->sourceRect.size.y),
            }));
        button.setEnabled(buttonProfile.enabled);
        return true;
    };
    if (!configureUtilityButton(m_closeButton, profile.closeButton) ||
        !configureUtilityButton(m_musicButton, profile.musicButton))
    {
        std::cerr << "[MainMenuScreen] Utility button skin is missing\n";
        return false;
    }

    if (!m_font.openFromFile(std::filesystem::path(
            "Assets/UI Elements/Fonts/MedievalSharp/"
            "MedievalSharp-Regular.ttf")))
    {
        std::cerr << "[MainMenuScreen] MedievalSharp font is missing\n";
        return false;
    }

    m_playButton.setBounds(resolveRect(profile.playHitArea));
    m_initialized = true;
    return true;
}

void MainMenuScreen::updatePointer(sf::Vector2f point)
{
    if (m_initialized)
    {
        m_playButton.updatePointer(point);
        m_closeButton.updatePointer(point);
        m_musicButton.updatePointer(point);
    }
}

bool MainMenuScreen::isPointerInteractive() const
{
    return m_playButton.isHovered() || m_playButton.isPressed() ||
           m_closeButton.isHovered() || m_closeButton.isPressed() ||
           m_musicButton.isHovered() || m_musicButton.isPressed();
}

bool MainMenuScreen::pointerPressed(sf::Vector2f point)
{
    if (!m_initialized)
    {
        return false;
    }

    return m_playButton.pointerPressed(point) ||
           m_closeButton.pointerPressed(point) ||
           m_musicButton.pointerPressed(point);
}

MainMenuEventResult MainMenuScreen::pointerReleased(sf::Vector2f point)
{
    if (!m_initialized)
    {
        return {};
    }

    const ButtonReleaseResult playResult =
        m_playButton.pointerReleased(point);
    const ButtonReleaseResult closeResult =
        m_closeButton.pointerReleased(point);
    const ButtonReleaseResult musicResult =
        m_musicButton.pointerReleased(point);
    if (playResult.activated)
    {
        return {true, MainMenuAction::PlayRequested};
    }
    if (closeResult.activated)
    {
        return {true, MainMenuAction::QuitRequested};
    }
    return {
        playResult.consumed || closeResult.consumed ||
            musicResult.consumed,
        MainMenuAction::None,
    };
}

void MainMenuScreen::draw(
    sf::RenderTarget& target,
    const UiAssets& assets) const
{
    if (!m_initialized)
    {
        return;
    }

    const MainMenuProfile& profile = mainMenuProfile();
    const NineSliceAssetView background =
        assets.nineSlice(profile.background.skin);
    if (background)
    {
        m_nineSliceRenderer.draw(
            target,
            *background.texture,
            *background.skin,
            profile.background);
    }

    const auto drawThreeSlice =
        [&target, &assets, this](
            const HorizontalThreeSliceWidget& widget)
    {
        const ThreeSliceAssetView asset =
            assets.threeSlice(widget.skin);
        if (asset)
        {
            m_threeSliceRenderer.draw(
                target,
                *asset.texture,
                *asset.skin,
                widget);
        }
    };

    drawThreeSlice(profile.headerRibbon);
    for (const HorizontalThreeSliceWidget& row : profile.swordRows)
    {
        drawThreeSlice(row);
    }

    const auto drawUtilityButton =
        [&target, &assets, this](
            const MainMenuUtilityButtonProfile& buttonProfile,
            const Button& button)
    {
        const SpriteAssetView slot =
            assets.sprite(buttonProfile.slotSkin);
        if (slot)
        {
            m_spriteRenderer.draw(
                target,
                *slot.texture,
                *slot.skin,
                {
                    buttonProfile.slotSkin,
                    buttonProfile.layout,
                    sf::Color::White,
                });
        }

        const SpriteAssetView icon =
            assets.sprite(buttonProfile.iconSkin);
        if (icon)
        {
            m_spriteRenderer.draw(
                target,
                *icon.texture,
                *icon.skin,
                {
                    buttonProfile.iconSkin,
                    buttonProfile.layout,
                    m_buttonColors.color(button.state()),
                });
        }
    };
    drawUtilityButton(profile.closeButton, m_closeButton);
    drawUtilityButton(profile.musicButton, m_musicButton);

    m_textRenderer.draw(target, m_font, profile.headerText);
    TextWidget playText = profile.playText;
    if (m_playButton.isPressed())
    {
        playText.style.fillColor = sf::Color(150, 125, 93);
    }
    else if (m_playButton.isHovered())
    {
        playText.style.fillColor = sf::Color(202, 143, 58);
    }
    m_textRenderer.draw(target, m_font, playText);
}
}

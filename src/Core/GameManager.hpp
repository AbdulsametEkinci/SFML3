#pragma once

#include "GameLoader.hpp"
#include "GamePresenter.hpp"
#include "WorldInteractionController.hpp"
#include "../Gameplay/GameSession.hpp"
#include "../Input/InputSnapshot.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <filesystem>
#include <optional>
#include <vector>

class GameManager
{
public:
    [[nodiscard]] bool initialize(const std::filesystem::path& mapPath);

    void update(float dt, const Input::InputSnapshot& input);
    void render(
        sf::RenderTarget& target,
        float presentationTime) const;
    [[nodiscard]] bool worldPointerPressed(sf::Vector2f position);
    [[nodiscard]] bool worldPointerReleased(sf::Vector2f position);
    void worldPointerMoved(sf::Vector2f position);
    [[nodiscard]] bool cancelBuildingPlacement();
    [[nodiscard]] bool clearArmySelection();
    [[nodiscard]] bool isWorldUiInteractive(sf::Vector2f position) const;
    void cancelWorldPointer();

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;
    [[nodiscard]] const Presentation::CameraTarget& cameraTarget() const;
    [[nodiscard]] const Presentation::ResourceStockpileState&
    resourceStockpile() const;

    // Direct access to the authoritative stockpile (not the one-frame-behind
    // snapshot). Used by event-driven consumers that need immediate values.
    [[nodiscard]] const Gameplay::ResourceStockpile&
    resourceStockpileDirect() const;

    // Forwards to the presenter's event publisher so UI can react to deposits
    // instead of polling the stockpile each frame.
    void subscribeDeposited(
        Presentation::GameplayEventPublisher::DepositedHandler handler);
    void subscribeResourceGranted(
        Presentation::GameplayEventPublisher::ResourceGrantedHandler handler);
    void subscribeDialogue(
        Presentation::GameplayEventPublisher::DialogueHandler handler);
    void subscribeDialogueCompleted(
        Presentation::GameplayEventPublisher::DialogueCompletedHandler handler);
    void subscribeDialogueClosed(
        Presentation::GameplayEventPublisher::DialogueClosedHandler handler);
    void advanceDialogue(EntityId actor, EntityId speaker);
    void selectDialogueChoice(
        EntityId actor,
        EntityId speaker,
        std::size_t choiceIndex);
    void closeDialogue(EntityId actor, EntityId speaker);
    void selectArmyUnits(
        EntityId exemplar,
        bool additive,
        bool allOfKind);
    [[nodiscard]] const std::vector<Presentation::ArmyRosterEntryState>&
    armyRoster() const;
    [[nodiscard]] WorldCommandCursorMode commandCursorAt(
        sf::Vector2f position) const;
    void playUiClick();

private:
    void updateSession(float dt, const Input::InputSnapshot& input);

    GameLoader m_loader;
    Gameplay::GameSession m_session;
    GamePresenter m_presenter;
    WorldInteractionController m_worldInteraction;
    bool m_showDebug = false;
    bool m_loaded = false;
};

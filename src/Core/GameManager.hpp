#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Presentation/WorldSnapshotRequest.hpp"
#include "../Presentation/VisualFeedbackSystem.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"
#include "../UI/WorldUiInteraction.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <filesystem>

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
    [[nodiscard]] bool isWorldUiInteractive(sf::Vector2f position) const;
    void cancelWorldPointer();

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;
    [[nodiscard]] const Presentation::CameraTarget& cameraTarget() const;
    [[nodiscard]] const Presentation::ResourceStockpileState&
    resourceStockpile() const;

private:
    [[nodiscard]] bool initializeRuntime(
        const std::filesystem::path& mapPath);
    void updateSession(float dt, const Input::InputSnapshot& input);
    void enqueueWorldUiAction(const UI::WorldUiAction& action);
    [[nodiscard]] Presentation::WorldSnapshotRequest
    snapshotRequest() const;
    void rebuildSnapshot();
    void drawPresentation(
        sf::RenderTarget& target,
        float presentationTime) const;

    Gameplay::GameSession m_session;
    Presentation::VisualFeedbackSystem m_visualFeedback;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    UI::WorldUiInteraction m_worldUiInteraction;
    Presentation::WorldSnapshot m_snapshot;
    bool m_showDebug = false;
    bool m_loaded = false;
};

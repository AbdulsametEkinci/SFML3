#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../Presentation/VisualFeedbackSystem.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Presentation/WorldSnapshotRequest.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

// Coordinates the read-only simulation-to-presentation boundary. It builds
// immutable snapshots and owns presentation-only feedback and renderers.
class GamePresentation
{
public:
    void reset();
    [[nodiscard]] bool initialize(Rendering::RenderScene scene);

    void update(
        float dt,
        const Gameplay::GameSession& session);
    void rebuild(const Gameplay::GameSession& session);
    void draw(
        sf::RenderTarget& target,
        float presentationTime,
        const World::GameWorld& world,
        bool showDebug) const;

    [[nodiscard]] int scenePixelWidth(
        const World::GameWorld& world) const;
    [[nodiscard]] int scenePixelHeight(
        const World::GameWorld& world) const;
    [[nodiscard]] const Presentation::WorldSnapshot& snapshot() const;

private:
    [[nodiscard]] static Presentation::WorldSnapshotRequest
    snapshotRequest(const Gameplay::GameSession& session);

    Presentation::VisualFeedbackSystem m_visualFeedback;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    Presentation::WorldSnapshot m_snapshot;
};

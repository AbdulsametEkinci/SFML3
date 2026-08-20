#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../Input/InputSnapshot.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <filesystem>

class GameManager
{
public:
    [[nodiscard]] bool initialize(const std::filesystem::path& mapPath);

    void update(float dt, const Input::InputSnapshot& input);
    void render(sf::RenderTarget& target) const;

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;
    [[nodiscard]] const Presentation::CameraTarget& cameraTarget() const;

private:
    void rebuildSnapshot();

    Gameplay::GameSession m_session;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    Presentation::WorldSnapshot m_snapshot;
    float m_animationTime = 0.0f;
    bool m_showDebug = false;
    bool m_loaded = false;
};

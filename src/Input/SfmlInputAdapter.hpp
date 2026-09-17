#pragma once

#include "InputBindings.hpp"
#include "InputSnapshot.hpp"

#include <SFML/Window/Event.hpp>

#include <array>
#include <optional>

namespace Input
{
enum class InputEventResult
{
    Ignored,
    QuitRequested,
};

// The only gameplay-input class that understands SFML key events. It owns
// edge detection and converts platform state into one-frame semantic input.
class SfmlInputAdapter
{
public:
    explicit SfmlInputAdapter(InputBindings bindings = {});

    [[nodiscard]] InputEventResult handleEvent(const sf::Event& event);
    [[nodiscard]] InputSnapshot captureSnapshot();
    [[nodiscard]] bool additiveSelectionHeld() const;
    void reset();

private:
    struct EdgeButton
    {
        void press();
        void release();
        [[nodiscard]] bool consumePressed();
        void reset();

        bool down = false;
        bool pressed = false;
    };

    [[nodiscard]] static sf::Vector2f movementFor(
        const MovementBindings& bindings);
    void handlePressed(sf::Keyboard::Key key);
    void handleReleased(sf::Keyboard::Key key);

    InputBindings m_bindings;
    EdgeButton m_primaryAttack;
    EdgeButton m_primaryDefend;
    EdgeButton m_primaryInteract;
    EdgeButton m_debugUnitAttack;
    EdgeButton m_archerAttack;
    EdgeButton m_toggleDebug;
    bool m_leftShiftDown = false;
    bool m_rightShiftDown = false;
    std::array<bool, 3> m_levelOverrideDown{};
    std::optional<int> m_pendingLevelOverride;
};
}

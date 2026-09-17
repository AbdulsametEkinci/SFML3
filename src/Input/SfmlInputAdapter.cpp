#include "SfmlInputAdapter.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <cstddef>
#include <utility>

namespace Input
{
SfmlInputAdapter::SfmlInputAdapter(InputBindings bindings)
    : m_bindings(std::move(bindings))
{
}

InputEventResult SfmlInputAdapter::handleEvent(const sf::Event& event)
{
    if (const auto* pressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (pressed->code == m_bindings.quit)
        {
            return InputEventResult::QuitRequested;
        }
        handlePressed(pressed->code);
    }
    else if (const auto* released = event.getIf<sf::Event::KeyReleased>())
    {
        handleReleased(released->code);
    }
    return InputEventResult::Ignored;
}

InputSnapshot SfmlInputAdapter::captureSnapshot()
{
    InputSnapshot snapshot;
    snapshot.primaryMovement = movementFor(m_bindings.primaryMovement);
    snapshot.debugUnitMovement =
        movementFor(m_bindings.debugUnitMovement);
    snapshot.archerMovement = movementFor(m_bindings.archerMovement);
    snapshot.primaryAttackPressed = m_primaryAttack.consumePressed();
    snapshot.primaryDefenceHeld = m_primaryDefend.down;
    snapshot.primaryInteractPressed = m_primaryInteract.consumePressed();
    snapshot.debugUnitAttackPressed =
        m_debugUnitAttack.consumePressed();
    snapshot.archerAttackPressed = m_archerAttack.consumePressed();
    snapshot.toggleDebugPressed = m_toggleDebug.consumePressed();
    snapshot.primaryLevelOverride = m_pendingLevelOverride;
    m_pendingLevelOverride.reset();
    return snapshot;
}

bool SfmlInputAdapter::additiveSelectionHeld() const
{
    return m_leftShiftDown || m_rightShiftDown;
}

void SfmlInputAdapter::reset()
{
    m_primaryAttack.reset();
    m_primaryDefend.reset();
    m_primaryInteract.reset();
    m_debugUnitAttack.reset();
    m_archerAttack.reset();
    m_toggleDebug.reset();
    m_leftShiftDown = false;
    m_rightShiftDown = false;
    m_levelOverrideDown.fill(false);
    m_pendingLevelOverride.reset();
}

void SfmlInputAdapter::EdgeButton::press()
{
    if (!down)
    {
        pressed = true;
    }
    down = true;
}

void SfmlInputAdapter::EdgeButton::release()
{
    down = false;
}

bool SfmlInputAdapter::EdgeButton::consumePressed()
{
    const bool result = pressed;
    pressed = false;
    return result;
}

void SfmlInputAdapter::EdgeButton::reset()
{
    down = false;
    pressed = false;
}

sf::Vector2f SfmlInputAdapter::movementFor(
    const MovementBindings& bindings)
{
    sf::Vector2f movement;
    if (sf::Keyboard::isKeyPressed(bindings.left))
    {
        movement.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(bindings.right))
    {
        movement.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(bindings.up))
    {
        movement.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(bindings.down))
    {
        movement.y += 1.0f;
    }
    return movement;
}

void SfmlInputAdapter::handlePressed(sf::Keyboard::Key key)
{
    if (key == m_bindings.primaryAttack)
    {
        m_primaryAttack.press();
    }
    if (key == m_bindings.primaryDefend)
    {
        m_primaryDefend.press();
    }
    if (key == m_bindings.primaryInteract)
    {
        m_primaryInteract.press();
    }
    if (key == m_bindings.debugUnitAttack)
    {
        m_debugUnitAttack.press();
    }
    if (key == m_bindings.archerAttack)
    {
        m_archerAttack.press();
    }
    if (key == sf::Keyboard::Key::LShift)
    {
        m_leftShiftDown = true;
    }
    if (key == sf::Keyboard::Key::RShift)
    {
        m_rightShiftDown = true;
    }
    if (key == m_bindings.toggleDebug)
    {
        m_toggleDebug.press();
    }

    for (std::size_t index = 0;
         index < m_levelOverrideDown.size();
         ++index)
    {
        if (key != m_bindings.primaryLevelOverrides[index] &&
            key != m_bindings.alternatePrimaryLevelOverrides[index])
        {
            continue;
        }
        if (!m_levelOverrideDown[index])
        {
            m_pendingLevelOverride = static_cast<int>(index);
        }
        m_levelOverrideDown[index] = true;
    }
}

void SfmlInputAdapter::handleReleased(sf::Keyboard::Key key)
{
    if (key == m_bindings.primaryAttack)
    {
        m_primaryAttack.release();
    }
    if (key == m_bindings.primaryDefend)
    {
        m_primaryDefend.release();
    }
    if (key == m_bindings.primaryInteract)
    {
        m_primaryInteract.release();
    }
    if (key == m_bindings.debugUnitAttack)
    {
        m_debugUnitAttack.release();
    }
    if (key == m_bindings.archerAttack)
    {
        m_archerAttack.release();
    }
    if (key == sf::Keyboard::Key::LShift)
    {
        m_leftShiftDown = false;
    }
    if (key == sf::Keyboard::Key::RShift)
    {
        m_rightShiftDown = false;
    }
    if (key == m_bindings.toggleDebug)
    {
        m_toggleDebug.release();
    }

    for (std::size_t index = 0;
         index < m_levelOverrideDown.size();
         ++index)
    {
        if (key == m_bindings.primaryLevelOverrides[index] ||
            key == m_bindings.alternatePrimaryLevelOverrides[index])
        {
            m_levelOverrideDown[index] = false;
        }
    }
}
}

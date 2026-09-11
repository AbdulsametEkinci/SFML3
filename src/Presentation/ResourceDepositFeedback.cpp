#include "ResourceDepositFeedback.hpp"

#include <algorithm>

namespace
{
constexpr float popupDuration = 1.25f;
}

namespace Presentation
{
void ResourceDepositFeedback::reset()
{
    m_active.clear();
}

void ResourceDepositFeedback::connect(GameplayEventPublisher& publisher)
{
    publisher.subscribeDeposited(
        [this](const Gameplay::ResourceDepositedEvent& event)
        {
            handleDeposit(event);
        });
}

void ResourceDepositFeedback::handleDeposit(
    const Gameplay::ResourceDepositedEvent& event)
{
    if (event.amount <= 0)
    {
        return;
    }
    m_active.push_back(
        {event.worker, event.kind, event.amount, event.position, 0.0f});
}

void ResourceDepositFeedback::update(float dt)
{
    const float elapsed = std::max(dt, 0.0f);
    for (ResourceDepositPopupState& popup : m_active)
    {
        popup.elapsed += elapsed;
    }
    m_active.erase(
        std::remove_if(
            m_active.begin(),
            m_active.end(),
            [](const ResourceDepositPopupState& popup)
            {
                return popup.elapsed >= popupDuration;
            }),
        m_active.end());
}

void ResourceDepositFeedback::apply(WorldSnapshot& snapshot) const
{
    snapshot.resourceDepositPopups = m_active;
}
}

#pragma once

#include "GameplayEventPublisher.hpp"
#include "WorldSnapshot.hpp"

#include <vector>

namespace Presentation
{
class ResourceDepositFeedback
{
public:
    void reset();
    void connect(GameplayEventPublisher& publisher);
    void update(float dt);
    void apply(WorldSnapshot& snapshot) const;

private:
    void handleDeposit(const Gameplay::ResourceDepositedEvent& event);

    std::vector<ResourceDepositPopupState> m_active;
};
}

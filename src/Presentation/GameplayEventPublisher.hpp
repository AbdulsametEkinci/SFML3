#pragma once

#include "../Event/Signal.hpp"
#include "../Gameplay/GameplayEvent.hpp"

#include <variant>

namespace Presentation
{
// One-way fan-out of confirmed gameplay facts to presentation/UI listeners.
// Domain-scoped (owned by GamePresenter, not a global service). Each frame it
// routes the typed gameplay buffer to per-type Signal<T> subscribers with a
// single visit pass, so listeners opt in by event type instead of each
// re-scanning the whole buffer.
class GameplayEventPublisher
{
public:
    using DepositedHandler =
        Events::Signal<Gameplay::ResourceDepositedEvent>::Handler;
    void subscribeDamaged(Events::Signal<Gameplay::EntityDamagedEvent>::Handler h)
    {
        m_damaged.subscribe(std::move(h));
    }
    void subscribeImpact(Events::Signal<Gameplay::AttackImpactEvent>::Handler h)
    {
        m_impact.subscribe(std::move(h));
    }
    void subscribeResolved(Events::Signal<Gameplay::AttackResolvedEvent>::Handler h)
    {
        m_resolved.subscribe(std::move(h));
    }
    void subscribeDefeated(Events::Signal<Gameplay::EntityDefeatedEvent>::Handler h)
    {
        m_defeated.subscribe(std::move(h));
    }
    void subscribeDeposited(Events::Signal<Gameplay::ResourceDepositedEvent>::Handler h)
    {
        m_deposited.subscribe(std::move(h));
    }
    void subscribeDepleted(Events::Signal<Gameplay::ResourceDepletedEvent>::Handler h)
    {
        m_depleted.subscribe(std::move(h));
    }

    void publish(const Gameplay::GameplayEventBuffer& buffer) const
    {
        for (const Gameplay::GameplayEvent& event : buffer)
        {
            std::visit(
                [this](const auto& inner)
                {
                    route(inner);
                },
                event);
        }
    }

private:
    void route(const Gameplay::EntityDamagedEvent& event) const { m_damaged.publish(event); }
    void route(const Gameplay::AttackImpactEvent& event) const { m_impact.publish(event); }
    void route(const Gameplay::AttackResolvedEvent& event) const { m_resolved.publish(event); }
    void route(const Gameplay::EntityDefeatedEvent& event) const { m_defeated.publish(event); }
    void route(const Gameplay::ResourceDepositedEvent& event) const { m_deposited.publish(event); }
    void route(const Gameplay::ResourceDepletedEvent& event) const { m_depleted.publish(event); }

    Events::Signal<Gameplay::EntityDamagedEvent> m_damaged;
    Events::Signal<Gameplay::AttackImpactEvent> m_impact;
    Events::Signal<Gameplay::AttackResolvedEvent> m_resolved;
    Events::Signal<Gameplay::EntityDefeatedEvent> m_defeated;
    Events::Signal<Gameplay::ResourceDepositedEvent> m_deposited;
    Events::Signal<Gameplay::ResourceDepletedEvent> m_depleted;
};
}

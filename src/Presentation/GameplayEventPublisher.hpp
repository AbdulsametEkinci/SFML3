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
    using ResourceGrantedHandler =
        Events::Signal<Gameplay::ResourceGrantedEvent>::Handler;
    using DialogueHandler =
        Events::Signal<Gameplay::DialoguePresentedEvent>::Handler;
    using DialogueOpenedHandler =
        Events::Signal<Gameplay::DialogueOpenedEvent>::Handler;
    using DialogueCompletedHandler =
        Events::Signal<Gameplay::DialogueCompletedEvent>::Handler;
    using DialogueChoiceHandler =
        Events::Signal<Gameplay::DialogueChoiceCommittedEvent>::Handler;
    using DialogueClosedHandler =
        Events::Signal<Gameplay::DialogueClosedEvent>::Handler;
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
    void subscribeResourceGranted(ResourceGrantedHandler h)
    {
        m_resourceGranted.subscribe(std::move(h));
    }
    void subscribeDialogue(DialogueHandler h)
    {
        m_dialogue.subscribe(std::move(h));
    }
    void subscribeDialogueOpened(DialogueOpenedHandler h)
    {
        m_dialogueOpened.subscribe(std::move(h));
    }
    void subscribeDialogueCompleted(DialogueCompletedHandler h)
    {
        m_dialogueCompleted.subscribe(std::move(h));
    }
    void subscribeDialogueChoice(DialogueChoiceHandler h)
    {
        m_dialogueChoice.subscribe(std::move(h));
    }
    void subscribeDialogueClosed(DialogueClosedHandler h)
    {
        m_dialogueClosed.subscribe(std::move(h));
    }
    void subscribeDepleted(Events::Signal<Gameplay::ResourceDepletedEvent>::Handler h)
    {
        m_depleted.subscribe(std::move(h));
    }
    void subscribeSwing(Events::Signal<Gameplay::SwingCue>::Handler h)
    {
        m_swing.subscribe(std::move(h));
    }
    void subscribeBlocked(Events::Signal<Gameplay::AttackBlockedEvent>::Handler h)
    {
        m_blocked.subscribe(std::move(h));
    }
    void subscribeWorkImpact(Events::Signal<Gameplay::WorkImpactCue>::Handler h)
    {
        m_workImpact.subscribe(std::move(h));
    }
    void subscribeFootstep(Events::Signal<Gameplay::FootstepCue>::Handler h)
    {
        m_footstep.subscribe(std::move(h));
    }
    void subscribeProjectileLaunched(
        Events::Signal<Gameplay::ProjectileLaunchedEvent>::Handler h)
    {
        m_projectileLaunched.subscribe(std::move(h));
    }
    void subscribeProjectileImpacted(
        Events::Signal<Gameplay::ProjectileImpactedEvent>::Handler h)
    {
        m_projectileImpacted.subscribe(std::move(h));
    }
    void subscribeBuildingCompleted(
        Events::Signal<Gameplay::BuildingCompletedEvent>::Handler h)
    {
        m_buildingCompleted.subscribe(std::move(h));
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
    void route(const Gameplay::BuildingCompletedEvent& event) const { m_buildingCompleted.publish(event); }
    Events::Signal<Gameplay::BuildingCompletedEvent> m_buildingCompleted;
    void route(const Gameplay::EntityDamagedEvent& event) const { m_damaged.publish(event); }
    void route(const Gameplay::AttackImpactEvent& event) const { m_impact.publish(event); }
    void route(const Gameplay::AttackResolvedEvent& event) const { m_resolved.publish(event); }
    void route(const Gameplay::EntityDefeatedEvent& event) const { m_defeated.publish(event); }
    void route(const Gameplay::ResourceDepositedEvent& event) const { m_deposited.publish(event); }
    void route(const Gameplay::ResourceGrantedEvent& event) const { m_resourceGranted.publish(event); }
    void route(const Gameplay::DialogueOpenedEvent& event) const { m_dialogueOpened.publish(event); }
    void route(const Gameplay::DialoguePresentedEvent& event) const { m_dialogue.publish(event); }
    void route(const Gameplay::DialogueCompletedEvent& event) const { m_dialogueCompleted.publish(event); }
    void route(const Gameplay::DialogueChoiceCommittedEvent& event) const { m_dialogueChoice.publish(event); }
    void route(const Gameplay::DialogueClosedEvent& event) const { m_dialogueClosed.publish(event); }
    void route(const Gameplay::ResourceDepletedEvent& event) const { m_depleted.publish(event); }
    void route(const Gameplay::ProjectileLaunchedEvent& event) const { m_projectileLaunched.publish(event); }
    void route(const Gameplay::ProjectileImpactedEvent& event) const { m_projectileImpacted.publish(event); }
    void route(const Gameplay::SwingCue& event) const { m_swing.publish(event); }
    void route(const Gameplay::AttackBlockedEvent& event) const { m_blocked.publish(event); }
    void route(const Gameplay::WorkImpactCue& event) const { m_workImpact.publish(event); }
    void route(const Gameplay::FootstepCue& event) const { m_footstep.publish(event); }

    Events::Signal<Gameplay::EntityDamagedEvent> m_damaged;
    Events::Signal<Gameplay::AttackImpactEvent> m_impact;
    Events::Signal<Gameplay::AttackResolvedEvent> m_resolved;
    Events::Signal<Gameplay::EntityDefeatedEvent> m_defeated;
    Events::Signal<Gameplay::ResourceDepositedEvent> m_deposited;
    Events::Signal<Gameplay::ResourceGrantedEvent> m_resourceGranted;
    Events::Signal<Gameplay::DialogueOpenedEvent> m_dialogueOpened;
    Events::Signal<Gameplay::DialoguePresentedEvent> m_dialogue;
    Events::Signal<Gameplay::DialogueCompletedEvent> m_dialogueCompleted;
    Events::Signal<Gameplay::DialogueChoiceCommittedEvent> m_dialogueChoice;
    Events::Signal<Gameplay::DialogueClosedEvent> m_dialogueClosed;
    Events::Signal<Gameplay::ResourceDepletedEvent> m_depleted;
    Events::Signal<Gameplay::ProjectileLaunchedEvent> m_projectileLaunched;
    Events::Signal<Gameplay::ProjectileImpactedEvent> m_projectileImpacted;
    Events::Signal<Gameplay::SwingCue> m_swing;
    Events::Signal<Gameplay::AttackBlockedEvent> m_blocked;
    Events::Signal<Gameplay::WorkImpactCue> m_workImpact;
    Events::Signal<Gameplay::FootstepCue> m_footstep;
};
}

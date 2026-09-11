#pragma once

#include "../World/EntityId.hpp"

namespace Gameplay
{
// Session-owned modal state. Dialogue content remains on the speaker entity;
// this state only identifies the conversation currently allowed to receive
// control intents and to suspend the rest of the simulation.
struct DialogueSessionState
{
    EntityId actor;
    EntityId speaker;

    [[nodiscard]] bool active() const
    {
        return actor && speaker;
    }

    [[nodiscard]] bool matches(
        EntityId candidateActor,
        EntityId candidateSpeaker) const
    {
        return active() && actor == candidateActor &&
               speaker == candidateSpeaker;
    }

    void begin(EntityId dialogueActor, EntityId dialogueSpeaker)
    {
        actor = dialogueActor;
        speaker = dialogueSpeaker;
    }

    void end()
    {
        actor = {};
        speaker = {};
    }
};
}

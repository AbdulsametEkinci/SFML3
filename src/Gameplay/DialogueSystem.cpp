#include "DialogueSystem.hpp"

#include "InteractionAreaQueries.hpp"

#include <limits>

namespace
{
void ensureQuestionState(DialogueComponent& dialogue)
{
    if (dialogue.completedQuestions.size() != dialogue.steps.size())
    {
        dialogue.completedQuestions.assign(dialogue.steps.size(), false);
    }
}

void beginInteraction(DialogueComponent& dialogue)
{
    ensureQuestionState(dialogue);
    dialogue.stepIndex = 0;
    dialogue.lineIndex = 0;
    dialogue.phase = DialoguePhase::Presenting;
    dialogue.selectedChoice.reset();
}

void announceOpeningIfNeeded(
    bool announce,
    EntityId actor,
    EntityId speaker,
    Gameplay::GameplayEventBuffer& outEvents)
{
    if (announce)
    {
        outEvents.emplace_back(
            Gameplay::DialogueOpenedEvent{actor, speaker});
    }
}

void present(
    EntityId actor,
    EntityId speaker,
    DialogueComponent& dialogue,
    Gameplay::DialogueSessionState& session,
    bool announceOpening,
    Gameplay::GameplayEventBuffer& outEvents)
{
    ensureQuestionState(dialogue);
    while (dialogue.stepIndex < dialogue.steps.size() &&
           std::holds_alternative<DialogueQuestionStep>(
               dialogue.steps[dialogue.stepIndex]) &&
           dialogue.completedQuestions[dialogue.stepIndex])
    {
        ++dialogue.stepIndex;
    }

    if (dialogue.stepIndex >= dialogue.steps.size())
    {
        dialogue.phase = DialoguePhase::Completed;
        session.end();
        outEvents.emplace_back(Gameplay::DialogueClosedEvent{actor, speaker});
        if (!dialogue.completionEmitted)
        {
            dialogue.completionEmitted = true;
            outEvents.emplace_back(
                Gameplay::DialogueCompletedEvent{actor, speaker});
        }
        return;
    }

    const DialogueStep& step = dialogue.steps[dialogue.stepIndex];
    if (const auto* speech = std::get_if<DialogueSpeechStep>(&step))
    {
        if (dialogue.lineIndex >= speech->lines.size())
        {
            ++dialogue.stepIndex;
            dialogue.lineIndex = 0;
            present(
                actor,
                speaker,
                dialogue,
                session,
                announceOpening,
                outEvents);
            return;
        }
        dialogue.phase = DialoguePhase::Presenting;
        announceOpeningIfNeeded(
            announceOpening, actor, speaker, outEvents);
        outEvents.emplace_back(Gameplay::DialoguePresentedEvent{
            actor,
            speaker,
            Gameplay::DialoguePresentationKind::Speech,
            speech->lines[dialogue.lineIndex],
            {},
            true,
            false,
        });
        return;
    }

    const auto& question = std::get<DialogueQuestionStep>(step);
    if (dialogue.phase == DialoguePhase::PresentingResponse &&
        dialogue.selectedChoice &&
        *dialogue.selectedChoice < question.options.size())
    {
        announceOpeningIfNeeded(
            announceOpening, actor, speaker, outEvents);
        outEvents.emplace_back(Gameplay::DialoguePresentedEvent{
            actor,
            speaker,
            Gameplay::DialoguePresentationKind::Response,
            question.options[*dialogue.selectedChoice].response,
            {},
            true,
            false,
        });
        return;
    }

    dialogue.phase = DialoguePhase::AwaitingChoice;
    dialogue.selectedChoice.reset();
    std::vector<std::string> choices;
    choices.reserve(question.options.size());
    for (const DialogueOption& option : question.options)
    {
        choices.push_back(option.label);
    }
    announceOpeningIfNeeded(
        announceOpening, actor, speaker, outEvents);
    outEvents.emplace_back(Gameplay::DialoguePresentedEvent{
        actor,
        speaker,
        Gameplay::DialoguePresentationKind::Question,
        question.question,
        std::move(choices),
        false,
        true,
    });
}

EntityId findSpeaker(
    EntityId actor,
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    const TransformComponent* actorTransform = components.getTransform(actor);
    const LevelComponent* actorLevel = components.getLevel(actor);
    const InteractRangeComponent* actorRange =
        components.getInteractRange(actor);
    if (!actorTransform || !actorLevel || !actorRange)
    {
        return {};
    }

    EntityId closest;
    float closestDistanceSquared = std::numeric_limits<float>::max();
    for (const EntityId target : entities.ids())
    {
        if (target == actor || !components.getDialogue(target))
        {
            continue;
        }
        const TransformComponent* targetTransform =
            components.getTransform(target);
        const LevelComponent* targetLevel = components.getLevel(target);
        const FacingComponent* targetFacing = components.getFacing(target);
        const InteractionArea* targetArea =
            components.getInteraction(target);
        if (!targetTransform || !targetLevel || !targetFacing ||
            !targetArea || targetLevel->current != actorLevel->current ||
            !InteractionAreaQueries::overlap(
                actorRange->area,
                actorTransform->position,
                *targetArea,
                targetTransform->position,
                targetFacing->horizontal()))
        {
            continue;
        }

        const sf::Vector2f delta =
            targetTransform->position - actorTransform->position;
        const float distanceSquared =
            delta.x * delta.x + delta.y * delta.y;
        if (!closest || distanceSquared < closestDistanceSquared)
        {
            closest = target;
            closestDistanceSquared = distanceSquared;
        }
    }
    return closest;
}
}

namespace Gameplay
{
void DialogueSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    ComponentRegistry& components,
    DialogueSessionState& session,
    GameplayEventBuffer& outEvents) const
{
    if (session.active() &&
        (!entities.contains(session.actor) ||
         !entities.contains(session.speaker) ||
         !components.getDialogue(session.speaker)))
    {
        const EntityId actor = session.actor;
        const EntityId speaker = session.speaker;
        session.end();
        outEvents.emplace_back(DialogueClosedEvent{actor, speaker});
    }

    for (const Intent& value : intents)
    {
        if (const auto* interact = std::get_if<InteractIntent>(&value))
        {
            if (session.active() || !entities.contains(interact->actor))
            {
                continue;
            }
            const EntityId speaker =
                findSpeaker(interact->actor, entities, components);
            if (DialogueComponent* dialogue = components.getDialogue(speaker))
            {
                session.begin(interact->actor, speaker);
                if (dialogue->phase == DialoguePhase::Completed)
                {
                    beginInteraction(*dialogue);
                }
                present(
                    interact->actor,
                    speaker,
                    *dialogue,
                    session,
                    true,
                    outEvents);
            }
            continue;
        }

        if (const auto* advance =
                std::get_if<AdvanceDialogueIntent>(&value))
        {
            if (!session.matches(advance->actor, advance->speaker))
            {
                continue;
            }
            DialogueComponent* dialogue =
                components.getDialogue(advance->speaker);
            if (!dialogue || dialogue->phase == DialoguePhase::AwaitingChoice ||
                dialogue->phase == DialoguePhase::Completed ||
                dialogue->stepIndex >= dialogue->steps.size())
            {
                continue;
            }

            if (std::holds_alternative<DialogueSpeechStep>(
                    dialogue->steps[dialogue->stepIndex]))
            {
                ++dialogue->lineIndex;
            }
            else
            {
                const auto& question = std::get<DialogueQuestionStep>(
                    dialogue->steps[dialogue->stepIndex]);
                const bool correct = dialogue->selectedChoice &&
                    *dialogue->selectedChoice ==
                        question.correctChoiceIndex;
                if (!correct)
                {
                    dialogue->lineIndex = 0;
                    dialogue->selectedChoice.reset();
                    dialogue->phase = DialoguePhase::Presenting;
                    session.end();
                    outEvents.emplace_back(DialogueClosedEvent{
                        advance->actor,
                        advance->speaker,
                    });
                    continue;
                }
                ensureQuestionState(*dialogue);
                dialogue->completedQuestions[dialogue->stepIndex] = true;
                ++dialogue->stepIndex;
                dialogue->lineIndex = 0;
                dialogue->selectedChoice.reset();
                dialogue->phase = DialoguePhase::Presenting;
            }
            present(
                advance->actor,
                advance->speaker,
                *dialogue,
                session,
                false,
                outEvents);
            continue;
        }

        if (const auto* close = std::get_if<CloseDialogueIntent>(&value))
        {
            if (!session.matches(close->actor, close->speaker))
            {
                continue;
            }
            DialogueComponent* dialogue =
                components.getDialogue(close->speaker);
            if (!dialogue || dialogue->phase == DialoguePhase::Completed)
            {
                continue;
            }
            dialogue->lineIndex = 0;
            dialogue->selectedChoice.reset();
            dialogue->phase = DialoguePhase::Presenting;
            session.end();
            outEvents.emplace_back(
                DialogueClosedEvent{close->actor, close->speaker});
            continue;
        }

        const auto* selection =
            std::get_if<SelectDialogueChoiceIntent>(&value);
        if (!selection)
        {
            continue;
        }
        if (!session.matches(selection->actor, selection->speaker))
        {
            continue;
        }
        DialogueComponent* dialogue =
            components.getDialogue(selection->speaker);
        if (!dialogue || dialogue->phase != DialoguePhase::AwaitingChoice ||
            dialogue->stepIndex >= dialogue->steps.size())
        {
            continue;
        }
        const auto* question = std::get_if<DialogueQuestionStep>(
            &dialogue->steps[dialogue->stepIndex]);
        if (!question || selection->choiceIndex >= question->options.size())
        {
            continue;
        }

        dialogue->selectedChoice = selection->choiceIndex;
        dialogue->phase = DialoguePhase::PresentingResponse;
        const bool correct =
            selection->choiceIndex == question->correctChoiceIndex;
        outEvents.emplace_back(DialogueChoiceCommittedEvent{
            selection->actor,
            selection->speaker,
            dialogue->stepIndex,
            selection->choiceIndex,
            correct,
        });
        present(
            selection->actor,
            selection->speaker,
            *dialogue,
            session,
            false,
            outEvents);
    }
}
}

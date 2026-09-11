#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

struct DialogueSpeechStep
{
    std::vector<std::string> lines;
};

struct DialogueOption
{
    std::string label;
    std::string response;
};

struct DialogueQuestionStep
{
    std::string question;
    std::vector<DialogueOption> options;
    // Current LDtk array convention: the first authored option is correct.
    // Kept as data so a future prefab field can author another index without
    // changing the state machine.
    std::size_t correctChoiceIndex = 0;
};

using DialogueStep =
    std::variant<DialogueSpeechStep, DialogueQuestionStep>;

enum class DialoguePhase
{
    Presenting,
    AwaitingChoice,
    PresentingResponse,
    Completed,
};

// Immutable authored steps plus the entity's persistent conversation cursor.
// Gameplay owns this state because choices may later drive rewards or quests.
struct DialogueComponent
{
    std::vector<DialogueStep> steps;
    std::size_t stepIndex = 0;
    std::size_t lineIndex = 0;
    DialoguePhase phase = DialoguePhase::Presenting;
    std::optional<std::size_t> selectedChoice;
    std::vector<bool> completedQuestions;
    // Dialogue content may be replayed, but completion-driven gameplay
    // effects (rewards, quest transitions, operations) must run only once.
    bool completionEmitted = false;
};

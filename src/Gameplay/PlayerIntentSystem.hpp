#pragma once

#include "ControlAssignments.hpp"
#include "GameplayIntent.hpp"
#include "../Input/InputSnapshot.hpp"

namespace Gameplay
{
class PlayerIntentSystem
{
public:
    void collect(
        const Input::InputSnapshot& input,
        const ControlAssignments& controls,
        IntentBuffer& outIntents) const;
};
}

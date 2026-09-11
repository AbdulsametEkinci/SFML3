#pragma once

#include <string>

// Authored dialogue payload. Presence of this component makes an entity a
// speech interaction candidate; gameplay does not inspect LDtk field names.
struct SpeechComponent
{
    std::string text;
};

#pragma once
#include "Patch.h"

// Factory presets: a full sound (psy::Patch) + a 16-step pattern each, in 6 folders of 20.
struct FactoryPreset
{
    const char* name;
    int pattern;                // index into Presets::patternText()
    psy::Patch patch;
};

namespace Presets
{
    int numFactory();
    const FactoryPreset& factory (int index);
    const char* patternText (int index);
    int numCategories();                 // 6 folders
    int perCategory();                   // 20 presets in each
    int categoryOf (int presetIndex);
    const char* categoryName (int category);
}

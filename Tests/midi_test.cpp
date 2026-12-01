// Writes the default pattern (+ a swung/transposed variant) to .mid files for checking.
#include <cstdio>
#include "MidiExport.h"
int main()
{
    psy::Pattern pat;
    psy::MidiExportSettings s; s.bpm = 128.0;
    auto a = psy::buildPatternMidi (pat, s);
    FILE* f = std::fopen ("pattern_default.mid", "wb"); std::fwrite (a.data(), 1, a.size(), f); std::fclose (f);

    s.swing = 0.5f; s.transpose = 5; s.length = 12; s.gate = 0.8f;
    auto b = psy::buildPatternMidi (pat, s);
    f = std::fopen ("pattern_variant.mid", "wb"); std::fwrite (b.data(), 1, b.size(), f); std::fclose (f);
    std::printf ("wrote %zu and %zu bytes\n", a.size(), b.size());
}

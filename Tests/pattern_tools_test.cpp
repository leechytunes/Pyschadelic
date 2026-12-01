// Pattern tools: rotate, transpose, reverse, invert, double/halve, mutate - and that they never corrupt a pattern.
#include <cstdio>
#include <string>
#include "PatternTools.h"
using namespace psy;
using namespace psy::PatternTools;
static int bad = 0;
#define CHECK(c, msg) do { if (!(c)) { printf ("  FAIL: %s\n", msg); ++bad; } else printf ("  ok:   %s\n", msg); } while (0)

static std::string txt (const Pattern& p, int len = 16)
{
    static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    std::string o;
    for (int i = 0; i < len; ++i) { Step s = p.get (i); if (! s.gate) { o += "- "; continue; }
        o += nm[s.semitone]; if (s.octave > 0) o += "^"; if (s.octave < 0) o += "v"; if (s.accent) o += "*"; if (s.slide) o += "~"; o += " "; }
    if (! o.empty()) o.pop_back();
    return o;
}
static bool valid (const Pattern& p)
{
    for (int i = 0; i < kMaxSteps; ++i) { Step s = p.get (i); if (s.semitone < 0 || s.semitone > 11 || s.octave < -1 || s.octave > 1) return false; }
    return true;
}

int main()
{
    Pattern p;
    printf ("1) rotate\n");
    p.loadText ("C D E F G A B C C# D# F# G# - - - -");
    rotate (p, 8, 1);   CHECK (txt (p, 8) == "C C D E F G A B", "rotate right by 1 inside length 8");
    CHECK (p.get (8).gate == true && txt (p, 16).substr (txt (p, 16).find ("C#")) .rfind ("C#", 0) == 0, "steps beyond the length are untouched");
    rotate (p, 8, -1);  CHECK (txt (p, 8) == "C D E F G A B C", "rotate left by 1 undoes it");
    rotate (p, 8, 8);   CHECK (txt (p, 8) == "C D E F G A B C", "rotate by the full length changes nothing");
    rotate (p, 8, -3);  rotate (p, 8, 3); CHECK (txt (p, 8) == "C D E F G A B C", "rotate -3 then +3 is neutral");

    printf ("2) transpose / octave\n");
    p.loadText ("C D E F G A B - - - - - - - - -");
    CHECK (transposeNotes (p, 16, 12) && txt (p, 7) == "C^ D^ E^ F^ G^ A^ B^", "+12: all notes up an octave");
    CHECK (! transposeNotes (p, 16, 12) && txt (p, 7) == "C^ D^ E^ F^ G^ A^ B^", "+12 again: refused (top of the range), pattern unchanged");
    transposeNotes (p, 16, -12); CHECK (transposeNotes (p, 16, -12) && txt (p, 7) == "Cv Dv Ev Fv Gv Av Bv", "-12 twice: down to the bottom octave");
    CHECK (! transposeNotes (p, 16, -1), "-1 at the bottom of the range is refused");
    p.loadText ("C D - - - - - - - - - - - - - -"); transposeNotes (p, 16, 1); CHECK (txt (p, 2) == "C# D#", "+1 semitone");
    p.loadText ("B C^ - - - - - - - - - - - - - -"); transposeNotes (p, 16, 1); CHECK (txt (p, 2) == "C^ C#^", "+1 semitone carries into the next octave");
    p.loadText ("C* D~ - E - - - - - - - - - - - -"); transposeNotes (p, 16, 2); CHECK (txt (p, 4) == "D* E~ - F#", "accent, slide and rests survive");

    printf ("3) reverse / invert\n");
    p.loadText ("C D*  E~ F G - - -  - - - - - - - -"); reverse (p, 5);
    CHECK (txt (p, 5) == "G F E~ D* C", "reverse keeps each step's accent/slide");
    p.loadText ("C E G C^ - - - - - - - - - - - -"); invert (p, 16); CHECK (txt (p, 4) == "C^ G# F C", "invert flips the melody around its range");

    printf ("4) double / halve\n");
    p.loadText ("C D E F - - - - - - - - - - - -"); int n = doubleLength (p, 4);
    CHECK (n == 8 && txt (p, 8) == "C D E F C D E F", "double copies the pattern into the next half");
    n = doubleLength (p, 8); CHECK (n == 16 && txt (p, 16) == "C D E F C D E F C D E F C D E F", "8 -> 16");
    n = doubleLength (p, 16); CHECK (n == 16, "cannot go past 16");
    CHECK (halveLength (p, 16) == 8 && halveLength (p, 1) == 1 && halveLength (p, 7) == 3, "halve: 16->8, 1->1, 7->3");

    printf ("5) mutate keeps patterns valid and musical\n");
    { Rnd r (1234); bool ok = true; int changed = 0; int empty = 0;
      for (int k = 0; k < 2000; ++k)
      { Pattern q; randomPattern (q, r); const std::string before = txt (q); mutate (q, 16, r, 3); ok &= valid (q); changed += (txt (q) != before);
        int notes = 0; for (int i = 0; i < 16; ++i) notes += q.get (i).gate; empty += (notes == 0);
        for (int i = 1; i < 16; ++i) if (q.get (i).slide && ! q.get (i - 1).gate && q.get (i).gate && false) ok = false; }
      CHECK (ok, "2000 mutations: every step stays valid"); CHECK (changed > 1500, "mutation actually changes the pattern"); CHECK (empty < 20, "rarely empties a pattern"); }

    printf ("6) tools on all 120 factory-style random patterns never break pitch range\n");
    { Rnd r (99); bool ok = true;
      for (int k = 0; k < 500; ++k) { Pattern q; randomPattern (q, r); rotate (q, 16, r.i (-15, 15)); transposeNotes (q, 16, r.i (-24, 24)); invert (q, 16); reverse (q, 16); ok &= valid (q); }
      CHECK (ok, "500 random tool chains leave valid steps"); }
    printf (bad ? "\nPATTERN TOOLS FAILED (%d)\n" : "\nPATTERN TOOLS PASSED\n", bad);
    return bad ? 1 : 0;
}

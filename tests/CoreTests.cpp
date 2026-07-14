// Minimal dependency-free test harness for the framework-agnostic core.
// Builds as a plain C++17 executable (no JUCE), so chord math can be verified
// without a plugin host.
#include "../source/core/ChordEngine.h"
#include "../source/core/ChordLibrary.h"
#include "../source/core/GridModel.h"
#include "../source/core/MidiMapping.h"
#include "../source/core/Voicing.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace chordy;

static int g_failures = 0;
static int g_checks = 0;

static void check (bool cond, const std::string& what)
{
    ++g_checks;
    if (! cond)
    {
        ++g_failures;
        std::printf ("  FAIL: %s\n", what.c_str());
    }
}

template <typename T>
static std::string vecToStr (const std::vector<T>& v)
{
    std::string s = "{";
    for (size_t i = 0; i < v.size(); ++i)
        s += (i ? "," : "") + std::to_string (v[i]);
    return s + "}";
}

static void checkNotes (const std::vector<int>& got,
                        const std::vector<int>& want,
                        const std::string& what)
{
    check (got == want, what + " expected " + vecToStr (want) + " got " + vecToStr (got));
}

int main()
{
    // --- Chromatic chords from root + quality (C4 = MIDI 60) ---
    checkNotes (chordFromQuality (60, Quality::majorTriad).notes, { 60, 64, 67 }, "C major triad");
    checkNotes (chordFromQuality (57, Quality::minor7).notes,     { 57, 60, 64, 67 }, "A minor 7");
    checkNotes (chordFromQuality (67, Quality::dominant7).notes,  { 67, 71, 74, 77 }, "G dominant 7");
    checkNotes (chordFromQuality (62, Quality::halfDiminished7).notes, { 62, 65, 68, 72 }, "D m7b5");
    check (chordFromQuality (60, Quality::major7).name == "Cmaj7", "Cmaj7 name");
    check (chordFromQuality (57, Quality::minor7).name == "Am7", "Am7 name");

    // --- Diatonic triads in C major ---
    // I = C, ii = Dm, iii = Em, IV = F, V = G, vi = Am, vii° = Bdim
    checkNotes (diatonicChord (60, Scale::major, 0, Extension::triad).notes, { 60, 64, 67 }, "C major I");
    checkNotes (diatonicChord (60, Scale::major, 1, Extension::triad).notes, { 62, 65, 69 }, "C major ii (Dm)");
    checkNotes (diatonicChord (60, Scale::major, 6, Extension::triad).notes, { 71, 74, 77 }, "C major vii (Bdim)");

    check (diatonicChord (60, Scale::major, 0, Extension::triad).roman == "I",   "I roman");
    check (diatonicChord (60, Scale::major, 1, Extension::triad).roman == "ii",  "ii roman");
    check (diatonicChord (60, Scale::major, 6, Extension::triad).roman == "vii°", "vii° roman");
    check (diatonicChord (60, Scale::major, 1, Extension::triad).name == "Dm",   "Dm name");

    // --- Diatonic sevenths in C major ---
    // V7 = G7, Imaj7 = Cmaj7, ii7 = Dm7
    checkNotes (diatonicChord (60, Scale::major, 4, Extension::seventh).notes, { 67, 71, 74, 77 }, "C major V7 (G7)");
    check (diatonicChord (60, Scale::major, 4, Extension::seventh).roman == "V7", "V7 roman");
    check (diatonicChord (60, Scale::major, 0, Extension::seventh).roman == "Imaj7", "Imaj7 roman");
    check (diatonicChord (60, Scale::major, 0, Extension::seventh).name == "Cmaj7", "Cmaj7 diatonic name");

    // --- Voicing: first inversion of C major raises the C an octave ---
    checkNotes (applyVoicing ({ 60, 64, 67 }, { 1, 0 }), { 64, 67, 72 }, "C major 1st inversion");
    checkNotes (applyVoicing ({ 60, 64, 67 }, { 0, 1 }), { 72, 76, 79 }, "C major +1 octave");
    checkNotes (applyVoicing ({ 60, 64, 67 }, { 0, -1 }), { 48, 52, 55 }, "C major -1 octave");

    // --- Grid model wires it together ---
    {
        GridConfig cfg; // C major, no shift
        checkNotes (chordForSlot (cfg, slotIndex (0, Column::triad)).notes, { 60, 64, 67 }, "slot I triad");
        checkNotes (chordForSlot (cfg, slotIndex (4, Column::seventh)).notes, { 67, 71, 74, 77 }, "slot V7");

        cfg.keyPitchClass = 2; // D major
        check (chordForSlot (cfg, slotIndex (0, Column::triad)).name == "D", "D major key tonic name");
    }

    // --- MIDI-learn mapping ---
    {
        MidiMapping m;
        m.assign ({ Trigger::Type::note, 36, 0 }, 5);
        m.assign ({ Trigger::Type::cc, 20, 1 }, 3);
        check (m.slotFor ({ Trigger::Type::note, 36, 1 }).value_or (-1) == 5, "note 36 any-channel match");
        check (m.slotFor ({ Trigger::Type::cc, 20, 1 }).value_or (-1) == 3, "cc 20 ch1 match");
        check (! m.slotFor ({ Trigger::Type::note, 40, 1 }).has_value(), "unmapped note misses");

        // Re-assigning a slot moves its trigger (a slot keeps at most one trigger).
        m.assign ({ Trigger::Type::note, 48, 0 }, 5);
        check (! m.slotFor ({ Trigger::Type::note, 36, 0 }).has_value(), "old trigger cleared on slot reassign");
        check (m.slotFor ({ Trigger::Type::note, 48, 0 }).value_or (-1) == 5, "new trigger active");

        // Round-trip serialisation.
        const auto text = m.serialise();
        auto m2 = MidiMapping::deserialise (text);
        check (m2.serialise() == text, "mapping serialise round-trip");
        check (m2.slotFor ({ Trigger::Type::cc, 20, 1 }).value_or (-1) == 3, "deserialised cc mapping");
    }

    std::printf ("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

#pragma once

#include "ChordLibrary.h"
#include <string>
#include <vector>

namespace chordy
{

// A concrete chord ready to be turned into MIDI note-ons.
struct Chord
{
    std::vector<int> notes;  // MIDI note numbers, low to high
    std::string name;        // e.g. "Cmaj7", "Am"
    std::string roman;       // e.g. "Imaj7", "vi" (empty for chromatic-view chords)
};

enum class Extension
{
    triad,   // 3-note stack
    seventh, // 4-note stack
};

// The default octave placement for the tonic (MIDI 60 = C4).
constexpr int defaultTonicMidi = 60;

// Build a diatonic chord by stacking thirds within the scale. degree is 0-based
// (0 = I, 5 = vi). tonicMidi is the MIDI note of the key's tonic. The resulting
// quality (major/minor/dim/aug) falls out of the scale automatically, which is
// what drives the roman-numeral casing in the name.
Chord diatonicChord (int tonicMidi, Scale scale, int degree, Extension ext);

// Build a chord from an explicit root + quality (chromatic / quality grid view).
Chord chordFromQuality (int rootMidi, Quality quality);

// Analyse the quality of a 3-note triad given as absolute MIDI notes; used for
// naming diatonic chords. Returns the closest matching triad quality.
Quality analyseTriad (const std::vector<int>& notes);

} // namespace chordy

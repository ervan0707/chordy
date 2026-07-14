#pragma once

#include <array>
#include <string>
#include <vector>

// Framework-agnostic music-theory primitives. No JUCE dependency so this
// compiles into unit tests as plain C++17.
namespace chordy
{

// Chord qualities used by the chromatic / quality grid view. Interval values
// are semitone offsets from the root.
enum class Quality
{
    majorTriad,
    minorTriad,
    diminished,
    augmented,
    sus2,
    sus4,
    dominant7,
    major7,
    minor7,
    halfDiminished7, // m7b5
    diminished7,
    major6,
    minor6,
    add9,
};

// Diatonic scales / modes used by the songwriting grid view.
enum class Scale
{
    major,
    naturalMinor,
    harmonicMinor,
    dorian,
    phrygian,
    lydian,
    mixolydian,
    locrian,
};

// Semitone intervals from the root for a given quality (e.g. major triad = 0,4,7).
const std::vector<int>& intervalsFor (Quality q);

// Short symbol appended to a root name, e.g. "m7", "maj7", "dim". Empty for a
// plain major triad.
const char* symbolFor (Quality q);

// Every quality, in display order.
const std::vector<Quality>& allQualities();

// Seven scale steps (semitone offsets within one octave) for the given scale.
const std::array<int, 7>& stepsFor (Scale scale);

// Human label for a scale, e.g. "Major", "Dorian".
const char* nameFor (Scale scale);

const std::vector<Scale>& allScales();

// Pitch-class name (0 = C .. 11 = B), sharps only, e.g. 1 -> "C#".
std::string pitchClassName (int pitchClass);

// Full note name with octave for a MIDI note, using the convention MIDI 60 = C4.
std::string noteName (int midiNote);

} // namespace chordy

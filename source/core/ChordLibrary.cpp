#include "ChordLibrary.h"

namespace chordy
{

namespace
{
struct QualityDef
{
    Quality q;
    const char* symbol;
    std::vector<int> intervals;
};

// Order here is the display order used by the chromatic grid view.
const std::vector<QualityDef>& qualityTable()
{
    static const std::vector<QualityDef> table = {
        { Quality::majorTriad,       "",      { 0, 4, 7 } },
        { Quality::minorTriad,       "m",     { 0, 3, 7 } },
        { Quality::diminished,       "dim",   { 0, 3, 6 } },
        { Quality::augmented,        "aug",   { 0, 4, 8 } },
        { Quality::sus2,             "sus2",  { 0, 2, 7 } },
        { Quality::sus4,             "sus4",  { 0, 5, 7 } },
        { Quality::dominant7,        "7",     { 0, 4, 7, 10 } },
        { Quality::major7,           "maj7",  { 0, 4, 7, 11 } },
        { Quality::minor7,           "m7",    { 0, 3, 7, 10 } },
        { Quality::halfDiminished7,  "m7b5",  { 0, 3, 6, 10 } },
        { Quality::diminished7,      "dim7",  { 0, 3, 6, 9 } },
        { Quality::major6,           "6",     { 0, 4, 7, 9 } },
        { Quality::minor6,           "m6",    { 0, 3, 7, 9 } },
        { Quality::add9,             "add9",  { 0, 4, 7, 14 } },
    };
    return table;
}

const QualityDef& defFor (Quality q)
{
    for (const auto& d : qualityTable())
        if (d.q == q)
            return d;
    return qualityTable().front();
}
} // namespace

const std::vector<int>& intervalsFor (Quality q)
{
    return defFor (q).intervals;
}

const char* symbolFor (Quality q)
{
    return defFor (q).symbol;
}

const std::vector<Quality>& allQualities()
{
    static std::vector<Quality> all = [] {
        std::vector<Quality> v;
        for (const auto& d : qualityTable())
            v.push_back (d.q);
        return v;
    }();
    return all;
}

const std::array<int, 7>& stepsFor (Scale scale)
{
    static const std::array<int, 7> majorS      { 0, 2, 4, 5, 7, 9, 11 };
    static const std::array<int, 7> naturalMinS { 0, 2, 3, 5, 7, 8, 10 };
    static const std::array<int, 7> harmonicMinS { 0, 2, 3, 5, 7, 8, 11 };
    static const std::array<int, 7> dorianS     { 0, 2, 3, 5, 7, 9, 10 };
    static const std::array<int, 7> phrygianS   { 0, 1, 3, 5, 7, 8, 10 };
    static const std::array<int, 7> lydianS     { 0, 2, 4, 6, 7, 9, 11 };
    static const std::array<int, 7> mixoS       { 0, 2, 4, 5, 7, 9, 10 };
    static const std::array<int, 7> locrianS    { 0, 1, 3, 5, 6, 8, 10 };

    switch (scale)
    {
        case Scale::major:         return majorS;
        case Scale::naturalMinor:  return naturalMinS;
        case Scale::harmonicMinor: return harmonicMinS;
        case Scale::dorian:        return dorianS;
        case Scale::phrygian:      return phrygianS;
        case Scale::lydian:        return lydianS;
        case Scale::mixolydian:    return mixoS;
        case Scale::locrian:       return locrianS;
    }
    return majorS;
}

const char* nameFor (Scale scale)
{
    switch (scale)
    {
        case Scale::major:         return "Major";
        case Scale::naturalMinor:  return "Natural Minor";
        case Scale::harmonicMinor: return "Harmonic Minor";
        case Scale::dorian:        return "Dorian";
        case Scale::phrygian:      return "Phrygian";
        case Scale::lydian:        return "Lydian";
        case Scale::mixolydian:    return "Mixolydian";
        case Scale::locrian:       return "Locrian";
    }
    return "Major";
}

const std::vector<Scale>& allScales()
{
    static const std::vector<Scale> all = {
        Scale::major, Scale::naturalMinor, Scale::harmonicMinor,
        Scale::dorian, Scale::phrygian, Scale::lydian,
        Scale::mixolydian, Scale::locrian,
    };
    return all;
}

std::string pitchClassName (int pitchClass)
{
    static const char* names[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    int pc = ((pitchClass % 12) + 12) % 12;
    return names[pc];
}

std::string noteName (int midiNote)
{
    // MIDI 60 = C4 convention.
    int octave = (midiNote / 12) - 1;
    return pitchClassName (midiNote % 12) + std::to_string (octave);
}

} // namespace chordy

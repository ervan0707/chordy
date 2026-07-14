#include "ChordEngine.h"
#include <algorithm>

namespace chordy
{

namespace
{
// Pitch classes of a chord relative to its lowest note, sorted & de-duped.
std::vector<int> relativePitchClasses (const std::vector<int>& notes)
{
    std::vector<int> pcs;
    if (notes.empty())
        return pcs;
    const int root = notes.front();
    for (int n : notes)
        pcs.push_back ((((n - root) % 12) + 12) % 12);
    std::sort (pcs.begin(), pcs.end());
    pcs.erase (std::unique (pcs.begin(), pcs.end()), pcs.end());
    return pcs;
}

std::vector<int> intervalPitchClasses (Quality q)
{
    std::vector<int> pcs;
    for (int i : intervalsFor (q))
        pcs.push_back (((i % 12) + 12) % 12);
    std::sort (pcs.begin(), pcs.end());
    pcs.erase (std::unique (pcs.begin(), pcs.end()), pcs.end());
    return pcs;
}

// Match a chord's pitch-class set against the quality table (restricted to
// entries with `size` distinct notes). Returns majorTriad as a safe fallback.
Quality analyse (const std::vector<int>& notes, int size)
{
    const auto target = relativePitchClasses (notes);
    for (Quality q : allQualities())
    {
        auto cand = intervalPitchClasses (q);
        if ((int) cand.size() == size && cand == target)
            return q;
    }
    return size >= 4 ? Quality::dominant7 : Quality::majorTriad;
}

bool isMinorish (Quality q)
{
    return q == Quality::minorTriad || q == Quality::diminished
        || q == Quality::minor7 || q == Quality::halfDiminished7
        || q == Quality::diminished7 || q == Quality::minor6;
}

bool isDiminished (Quality q)
{
    return q == Quality::diminished || q == Quality::halfDiminished7
        || q == Quality::diminished7;
}

bool isAugmented (Quality q) { return q == Quality::augmented; }

std::string romanNumeral (int degree, Quality triadQ, Quality fullQ, Extension ext)
{
    static const char* upper[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* lower[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };

    const bool minor = isMinorish (triadQ);
    std::string r = (minor ? lower : upper)[degree % 7];

    if (ext == Extension::triad)
    {
        if (isDiminished (triadQ)) r += "°"; // °
        else if (isAugmented (triadQ)) r += "+";
        return r;
    }

    // Seventh: case already conveys major/minor, so keep the suffix compact.
    switch (fullQ)
    {
        case Quality::major7:          r += "maj7"; break;
        case Quality::halfDiminished7: r += "ø7"; break; // ø7
        case Quality::diminished7:     r += "°7"; break; // °7
        default:                       r += "7";      break;  // dom7 / min7
    }
    return r;
}
} // namespace

Quality analyseTriad (const std::vector<int>& notes)
{
    return analyse (notes, 3);
}

Chord diatonicChord (int tonicMidi, Scale scale, int degree, Extension ext)
{
    const auto& steps = stepsFor (scale);
    const int count = (ext == Extension::seventh) ? 4 : 3;

    Chord c;
    for (int i = 0; i < count; ++i)
    {
        const int degIndex = degree + 2 * i; // stack thirds: degree, +2, +4, +6
        const int octave = degIndex / 7;
        const int step = degIndex % 7;
        c.notes.push_back (tonicMidi + steps[(size_t) step] + 12 * octave);
    }

    const Quality triadQ = analyse ({ c.notes[0], c.notes[1], c.notes[2] }, 3);
    const Quality fullQ = analyse (c.notes, count);

    const int rootPc = c.notes.front() % 12;
    c.name = pitchClassName (rootPc) + std::string (symbolFor (fullQ));
    c.roman = romanNumeral (degree, triadQ, fullQ, ext);
    return c;
}

Chord chordFromQuality (int rootMidi, Quality quality)
{
    Chord c;
    for (int iv : intervalsFor (quality))
        c.notes.push_back (rootMidi + iv);

    c.name = pitchClassName (rootMidi % 12) + std::string (symbolFor (quality));
    c.roman.clear();
    return c;
}

} // namespace chordy

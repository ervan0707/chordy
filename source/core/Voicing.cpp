#include "Voicing.h"
#include <algorithm>

namespace chordy
{

std::vector<int> applyVoicing (std::vector<int> notes, const VoicingParams& params)
{
    if (notes.empty())
        return notes;

    std::sort (notes.begin(), notes.end());

    // Each inversion moves the current lowest note up one octave.
    const int inversions = params.inversion % (int) notes.size();
    for (int i = 0; i < inversions; ++i)
    {
        notes.front() += 12;
        std::sort (notes.begin(), notes.end());
    }

    for (int& n : notes)
        n += params.octaveShift * 12;

    // Clamp into the valid MIDI range and re-sort.
    for (int& n : notes)
        n = std::max (0, std::min (127, n));
    std::sort (notes.begin(), notes.end());
    return notes;
}

} // namespace chordy

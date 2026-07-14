#pragma once

#include <vector>

namespace chordy
{

struct VoicingParams
{
    int inversion = 0;   // number of lowest notes raised by an octave
    int octaveShift = 0; // whole-chord octave transpose
};

// Apply an inversion and octave shift to a set of MIDI notes. Notes are clamped
// to the valid MIDI range [0, 127] and returned sorted low-to-high.
std::vector<int> applyVoicing (std::vector<int> notes, const VoicingParams& params);

} // namespace chordy

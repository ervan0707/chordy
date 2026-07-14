#include "GridModel.h"
#include "Voicing.h"

namespace chordy
{

Chord chordForSlot (const GridConfig& cfg, int slot)
{
    if (slot < 0 || slot >= kNumSlots)
        return {};

    const int degree = degreeOf (slot);
    const Extension ext = (columnOf (slot) == Column::seventh) ? Extension::seventh
                                                               : Extension::triad;

    // Place the tonic near middle C (MIDI 60 = C4), offset by the key.
    const int tonicMidi = 60 + cfg.keyPitchClass;

    Chord c = diatonicChord (tonicMidi, cfg.scale, degree, ext);
    c.notes = applyVoicing (std::move (c.notes), { cfg.inversion, cfg.octaveShift });
    return c;
}

} // namespace chordy

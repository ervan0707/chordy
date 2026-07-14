#pragma once

#include "ChordEngine.h"
#include "ChordLibrary.h"

namespace chordy
{

// Global settings that shape every chord in the diatonic grid.
struct GridConfig
{
    int keyPitchClass = 0;         // 0 = C .. 11 = B
    Scale scale = Scale::major;
    int octaveShift = 0;           // whole-grid octave transpose
    int inversion = 0;             // inversion applied to every chord
};

// Grid geometry. Rows are the seven scale degrees (I..vii); columns are chord
// variations. Kept as constants so both the UI and the audio thread agree on
// slot indexing, and so the grid is easy to widen later.
constexpr int kNumDegrees = 7;

enum class Column { triad = 0, seventh = 1 };
constexpr int kNumColumns = 2;

constexpr int kNumSlots = kNumDegrees * kNumColumns;

inline int slotIndex (int degree, Column col)
{
    return degree * kNumColumns + static_cast<int> (col);
}

inline int degreeOf (int slot) { return slot / kNumColumns; }
inline Column columnOf (int slot) { return static_cast<Column> (slot % kNumColumns); }

// The single source of truth for "what chord does this slot play". Used by the
// audio thread (to emit notes) and the editor (to draw labels), so the two can
// never disagree. Returns an empty Chord for out-of-range slots.
Chord chordForSlot (const GridConfig& cfg, int slot);

} // namespace chordy

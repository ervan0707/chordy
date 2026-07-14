#pragma once

#include "ChordCell.h"
#include "../core/GridModel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

namespace chordy
{

class ChordyAudioProcessor;

// The chord matrix: 7 rows (scale degrees I..vii) x 2 columns (triad / 7th).
// Column headers are drawn above the grid.
class ChordGridComponent : public juce::Component
{
public:
    explicit ChordGridComponent (ChordyAudioProcessor&);

    void resized() override;
    void paint (juce::Graphics&) override;

    void refreshLabels();  // recompute chord names for the current key/scale
    void refreshBadges();  // update the "learned" badges from the mapping
    void setLearnMode (bool);
    void setArmedSlot (int slot); // -1 = none

private:
    ChordyAudioProcessor& processor;
    std::array<std::unique_ptr<ChordCell>, kNumSlots> cells;
    int armedSlot = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordGridComponent)
};

} // namespace chordy

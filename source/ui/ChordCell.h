#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace chordy
{

// One chord button in the grid. Draws the roman numeral + chord name, shows a
// "learned" badge when a controller trigger is mapped to it, and reports
// press/release (to sound the chord) or selection (while in MIDI-learn mode).
class ChordCell : public juce::Component
{
public:
    explicit ChordCell (int slot) : slotIndex (slot) {}

    std::function<void (int slot, bool on)> onTrigger; // mouse press / release
    std::function<void (int slot)> onSelectForLearn;   // click while learning

    void setChord (juce::String romanText, juce::String nameText);
    void setBadge (juce::String badgeText);
    void setLearnMode (bool shouldLearn);
    void setArmed (bool shouldArm); // waiting to capture a control
    void setActive (bool shouldBeActive);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    const int slotIndex;
    juce::String roman, name, badge;
    bool learnMode = false, armed = false, active = false, pressed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordCell)
};

} // namespace chordy

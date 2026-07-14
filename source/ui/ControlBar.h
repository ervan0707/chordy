#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

namespace chordy
{

// Top strip: Key + Scale selectors, Octave + Inversion, and the MIDI-Learn
// toggle. Selectors/sliders bind directly to the plugin parameters via APVTS
// attachments so host automation and this UI stay in sync.
class ControlBar : public juce::Component
{
public:
    explicit ControlBar (juce::AudioProcessorValueTreeState& state);

    void resized() override;

    // Fired when the Learn button is toggled on/off.
    std::function<void (bool learning)> onLearnToggled;

    // Fired when the MIDI-output destination is changed (index into the list;
    // 0 = Off).
    std::function<void (int index)> onMidiOutChanged;

    void setLearning (bool learning);

    // Repopulate the MIDI-output selector (names) and set the current selection.
    void setMidiOutList (const juce::StringArray& names, int selectedIndex);

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    juce::Label keyLabel, scaleLabel, octaveLabel, inversionLabel, midiOutLabel, soundLabel;
    juce::ComboBox keyBox, scaleBox, midiOutBox, soundBox;
    juce::Slider octaveSlider, inversionSlider;
    juce::TextButton learnButton { "MIDI Learn" };

    std::unique_ptr<APVTS::ComboBoxAttachment> keyAtt, scaleAtt, soundAtt;
    std::unique_ptr<APVTS::SliderAttachment> octaveAtt, inversionAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlBar)
};

} // namespace chordy

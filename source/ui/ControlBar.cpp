#include "ControlBar.h"
#include "../core/ChordLibrary.h"
#include "../plugin/BuiltinSynth.h"

namespace chordy
{

ControlBar::ControlBar (juce::AudioProcessorValueTreeState& state)
{
    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions (12.0f)));
        l.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
        addAndMakeVisible (l);
    };

    setupLabel (keyLabel, "Key");
    setupLabel (scaleLabel, "Scale");
    setupLabel (octaveLabel, "Octave");
    setupLabel (inversionLabel, "Inv");
    setupLabel (midiOutLabel, "MIDI Out");
    setupLabel (soundLabel, "Sound");

    // Populate the choice boxes to match the parameter's choices (ids 1..N).
    for (int pc = 0; pc < 12; ++pc)
        keyBox.addItem (pitchClassName (pc), pc + 1);
    int id = 1;
    for (auto s : allScales())
        scaleBox.addItem (nameFor (s), id++);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);

    int sid = 1;
    for (const auto& name : soundOptionNames())
        soundBox.addItem (name, sid++);
    addAndMakeVisible (soundBox);

    auto setupSlider = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::IncDecButtons);
        s.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 22);
        addAndMakeVisible (s);
    };
    setupSlider (octaveSlider);
    setupSlider (inversionSlider);

    keyAtt = std::make_unique<APVTS::ComboBoxAttachment> (state, "key", keyBox);
    scaleAtt = std::make_unique<APVTS::ComboBoxAttachment> (state, "scale", scaleBox);
    soundAtt = std::make_unique<APVTS::ComboBoxAttachment> (state, "voice", soundBox);
    octaveAtt = std::make_unique<APVTS::SliderAttachment> (state, "octave", octaveSlider);
    inversionAtt = std::make_unique<APVTS::SliderAttachment> (state, "inversion", inversionSlider);

    addAndMakeVisible (midiOutBox);
    midiOutBox.setTextWhenNothingSelected ("Off");
    midiOutBox.onChange = [this]
    {
        if (onMidiOutChanged)
            onMidiOutChanged (midiOutBox.getSelectedItemIndex());
    };

    learnButton.setClickingTogglesState (true);
    learnButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffff9500));
    learnButton.onClick = [this]
    {
        if (onLearnToggled)
            onLearnToggled (learnButton.getToggleState());
    };
    addAndMakeVisible (learnButton);
}

void ControlBar::setLearning (bool learning)
{
    learnButton.setToggleState (learning, juce::dontSendNotification);
}

void ControlBar::setMidiOutList (const juce::StringArray& names, int selectedIndex)
{
    midiOutBox.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i)
        midiOutBox.addItem (names[i], i + 1);
    midiOutBox.setSelectedItemIndex (selectedIndex, juce::dontSendNotification);
}

void ControlBar::resized()
{
    auto area = getLocalBounds().reduced (8, 4);
    auto row1 = area.removeFromTop (area.getHeight() / 2);
    auto row2 = area;

    auto field = [] (juce::Rectangle<int>& r, juce::Label& lab, juce::Component& ctrl,
                     int labelW, int ctrlW)
    {
        lab.setBounds (r.removeFromLeft (labelW).withSizeKeepingCentre (labelW, 22));
        ctrl.setBounds (r.removeFromLeft (ctrlW).withSizeKeepingCentre (ctrlW, 26));
        r.removeFromLeft (8);
    };

    field (row1, keyLabel, keyBox, 30, 56);
    field (row1, scaleLabel, scaleBox, 38, 120);
    field (row1, octaveLabel, octaveSlider, 48, 92);
    field (row1, inversionLabel, inversionSlider, 26, 92);

    learnButton.setBounds (row2.removeFromRight (104).withSizeKeepingCentre (104, 26));
    row2.removeFromRight (10);
    field (row2, soundLabel, soundBox, 42, 118);
    field (row2, midiOutLabel, midiOutBox, 54, row2.getWidth() - 54 - 8);
}

} // namespace chordy

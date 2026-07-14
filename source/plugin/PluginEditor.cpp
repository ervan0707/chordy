#include "PluginEditor.h"

namespace chordy
{

namespace
{
bool sameConfig (const GridConfig& a, const GridConfig& b)
{
    return a.keyPitchClass == b.keyPitchClass && a.scale == b.scale
        && a.octaveShift == b.octaveShift && a.inversion == b.inversion;
}
} // namespace

ChordyAudioProcessorEditor::ChordyAudioProcessorEditor (ChordyAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p), controlBar (p.apvts), grid (p)
{
    title.setText ("Chordy", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (title);

    addAndMakeVisible (controlBar);
    addAndMakeVisible (grid);

    controlBar.onLearnToggled = [this] (bool on)
    {
        learning = on;
        grid.setLearnMode (on);
        if (! on)
            processor.setLearnSlot (-1);
    };

    controlBar.onMidiOutChanged = [this] (int index)
    {
        processor.setMidiOutputByIndex (index);
    };
    controlBar.setMidiOutList (processor.getMidiOutputNames(),
                               processor.getCurrentMidiOutputIndex());

    lastConfig = processor.buildConfig();

    setResizable (true, true);
    setResizeLimits (560, 460, 1000, 1000);
    setSize (620, 560);

    startTimerHz (30);
}

ChordyAudioProcessorEditor::~ChordyAudioProcessorEditor()
{
    stopTimer();
}

void ChordyAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1e26));
}

void ChordyAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();
    title.setBounds (r.removeFromTop (36).reduced (12, 4));
    controlBar.setBounds (r.removeFromTop (72));
    grid.setBounds (r.reduced (8));
}

void ChordyAudioProcessorEditor::timerCallback()
{
    // Apply any MIDI-learn captures produced by the audio thread.
    LearnResult lr;
    bool changed = false;
    while (processor.popLearnResult (lr))
    {
        processor.editableMapping().assign (lr.trigger, lr.slot);
        processor.publishMapping();
        changed = true;
    }
    if (changed)
    {
        grid.refreshBadges();
        grid.setArmedSlot (-1);
    }

    // Refresh chord labels if the key/scale/voicing changed (host or UI).
    const GridConfig cfg = processor.buildConfig();
    if (! sameConfig (cfg, lastConfig))
    {
        grid.refreshLabels();
        lastConfig = cfg;
    }

    // Every ~2s, refresh the MIDI-output list if devices appeared/disappeared
    // (e.g. the user just enabled the IAC bus in Audio MIDI Setup).
    if (++refreshTicks >= 60)
    {
        refreshTicks = 0;
        const auto names = processor.getMidiOutputNames();
        if (names.size() != lastMidiOutCount)
        {
            lastMidiOutCount = names.size();
            controlBar.setMidiOutList (names, processor.getCurrentMidiOutputIndex());
        }
    }
}

} // namespace chordy

#pragma once

#include "PluginProcessor.h"
#include "../ui/ChordGridComponent.h"
#include "../ui/ControlBar.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace chordy
{

class ChordyAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit ChordyAudioProcessorEditor (ChordyAudioProcessor&);
    ~ChordyAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    ChordyAudioProcessor& processor;
    juce::Label title;
    ControlBar controlBar;
    ChordGridComponent grid;

    bool learning = false;
    GridConfig lastConfig;
    int refreshTicks = 0;
    int lastMidiOutCount = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordyAudioProcessorEditor)
};

} // namespace chordy

#pragma once

#include "BuiltinSynth.h"
#include "SoundFontSynth.h"
#include "PluginCommon.h"
#include "../core/GridModel.h"
#include "../core/MidiMapping.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>

namespace chordy
{

class ChordyAudioProcessor : public juce::AudioProcessor
{
public:
    ChordyAudioProcessor();
    ~ChordyAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chordy"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- Chordy API used by the editor (message thread) ---
    juce::AudioProcessorValueTreeState apvts;

    // Read the current grid settings from the parameters.
    GridConfig buildConfig() const;

    // Editor (mouse) triggers a chord slot on/off.
    void triggerSlotFromUI (int slot, bool on);

    // MIDI-learn: arm a slot to capture the next incoming note/CC (-1 = disarmed).
    void setLearnSlot (int slot) { learnSlot.store (slot); }
    int getLearnSlot() const { return learnSlot.load(); }
    bool popLearnResult (LearnResult& out) { return learnResults.pop (out); }

    // Mapping is edited on the message thread, then published to the audio thread.
    MidiMapping& editableMapping() { return editMapping; }
    void publishMapping();

    // --- MIDI output routing (send generated chords to a virtual bus for
    // recording; index 0 = "Off / built-in synth only") ---
    juce::StringArray getMidiOutputNames() const;   // ["Off", <device names>...]
    void setMidiOutputByIndex (int index);          // message thread
    int getCurrentMidiOutputIndex() const;          // message thread

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void handleTrigger (const GridConfig&, int slot, bool on, juce::uint8 velocity,
                        juce::MidiBuffer& synthMidi, juce::MidiBuffer& outMidi, int samplePos);

    juce::Synthesiser synth; // oscillator presets
    SoundFontSynth piano;    // default "Piano" sound (bundled SoundFont)

    std::atomic<float>* keyParam = nullptr;
    std::atomic<float>* scaleParam = nullptr;
    std::atomic<float>* octaveParam = nullptr;
    std::atomic<float>* inversionParam = nullptr;
    std::atomic<float>* voiceParam = nullptr;

    SpscQueue<UiChordEvent, 256> uiEvents;
    SpscQueue<LearnResult, 64> learnResults;
    std::atomic<int> learnSlot { -1 };

    // editMapping: message thread. audioMapping: audio thread. Guarded snapshot.
    MidiMapping editMapping;
    MidiMapping audioMapping;
    juce::SpinLock mappingLock;

    // Notes currently sounding per slot (audio thread only), for matched note-offs.
    std::array<std::vector<int>, kNumSlots> activeNotes;

    // MIDI output device (e.g. an IAC bus). Opened on the message thread, used on
    // the audio thread under a try-lock. Empty identifier = disabled.
    void openMidiOutput (const juce::String& identifier); // message thread
    std::unique_ptr<juce::MidiOutput> midiOut;
    juce::String midiOutIdentifier;
    juce::SpinLock midiOutLock;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordyAudioProcessor)
};

} // namespace chordy

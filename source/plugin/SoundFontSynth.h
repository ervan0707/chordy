#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

// Forward-declared so tsf.h stays confined to SoundFontSynth.cpp.
struct tsf;

namespace chordy
{

// Plays a bundled SoundFont (SF2) piano via TinySoundFont. This is the default
// "Sound"; the oscillator synth in BuiltinSynth covers the other presets.
//
// Threading: prepare() runs on the message/prepare thread and does all
// allocation (loading the bank, reserving voices, sizing the scratch buffer).
// renderBlock()/allNotesOff() run on the audio thread and never allocate.
class SoundFontSynth
{
public:
    SoundFontSynth() = default;
    ~SoundFontSynth();

    SoundFontSynth (const SoundFontSynth&) = delete;
    SoundFontSynth& operator= (const SoundFontSynth&) = delete;

    // Load the embedded SF2 (idempotent), set sample rate, reserve voices, and
    // size the render scratch buffer to maxBlock samples.
    void prepare (double sampleRate, int maxBlock);

    // Render `numSamples` into `output`, applying the note on/off events in
    // `midi` at their sample offsets (piano preset). Adds nothing if unloaded.
    void renderBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi, int numSamples);

    // Silence all sounding voices (e.g. on prepareToPlay / transport reset).
    void allNotesOff();

    bool isLoaded() const { return sf != nullptr; }

private:
    void renderChunk (juce::AudioBuffer<float>& output, int startSample, int numSamples);

    tsf* sf = nullptr;
    int pianoPreset = 0;
    double preparedSampleRate = 0.0;
    std::vector<float> scratch; // interleaved stereo, 2 * maxBlock
};

} // namespace chordy

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

namespace chordy
{

enum class Waveform { sine, triangle, square, saw };

// A selectable built-in voice: oscillator + envelope + a one-pole lowpass to
// tame harshness. These are the entries in the "Sound" dropdown.
struct SynthPreset
{
    const char* name;
    Waveform wave;
    float attack, decay, sustain, release; // seconds / 0..1
    float cutoffHz;                         // lowpass cutoff
    float level;                            // per-voice gain
};

const std::vector<SynthPreset>& synthPresets();
juce::StringArray synthPresetNames();

// The "Sound" dropdown: "Piano" (bundled SoundFont, the default) followed by the
// oscillator presets above. Index 0 is the piano; index N maps to oscillator
// preset N-1. Used for both the parameter choices and the UI so they stay in sync.
constexpr int kPianoSoundIndex = 0;
juce::StringArray soundOptionNames();

struct SynthSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class SynthVoice : public juce::SynthesiserVoice
{
public:
    // Voices read the currently selected preset index from this parameter so
    // changing the dropdown affects new notes immediately.
    void setPresetParam (std::atomic<float>* param) { presetParam = param; }

    bool canPlaySound (juce::SynthesiserSound* s) override;
    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>&, int startSample, int numSamples) override;

private:
    float nextOscSample();

    std::atomic<float>* presetParam = nullptr;
    SynthPreset preset { "", Waveform::sine, 0.01f, 0.2f, 0.8f, 0.3f, 6000.0f, 0.18f };

    double phase = 0.0;    // 0..1
    double phaseInc = 0.0; // cycles per sample
    float velocityGain = 0.0f;

    float lpState = 0.0f;
    float lpCoeff = 1.0f;

    juce::ADSR adsr;
};

// Populate a Synthesiser with voices + a sound, wiring the preset parameter.
void configureSynth (juce::Synthesiser& synth, std::atomic<float>* presetParam, int numVoices = 16);

} // namespace chordy

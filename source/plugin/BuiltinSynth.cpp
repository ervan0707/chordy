#include "BuiltinSynth.h"
#include <cmath>

namespace chordy
{

const std::vector<SynthPreset>& synthPresets()
{
    // name, waveform, A, D, S, R, cutoffHz, level
    static const std::vector<SynthPreset> presets = {
        { "Sine Pad",      Waveform::sine,     0.02f, 0.30f, 0.80f, 0.45f, 8000.0f, 0.20f },
        { "Warm Saw",      Waveform::saw,      0.01f, 0.20f, 0.75f, 0.35f, 1800.0f, 0.14f },
        { "Soft Triangle", Waveform::triangle, 0.01f, 0.25f, 0.80f, 0.40f, 5000.0f, 0.18f },
        { "Square Lead",   Waveform::square,   0.005f,0.15f, 0.70f, 0.25f, 3000.0f, 0.12f },
        { "Pluck",         Waveform::saw,      0.002f,0.18f, 0.00f, 0.15f, 2600.0f, 0.16f },
        { "Organ",         Waveform::square,   0.002f,0.00f, 1.00f, 0.06f, 6000.0f, 0.12f },
        // Silent: use when routing MIDI out to another instrument (e.g. a
        // GarageBand Grand Piano track) so you don't hear Chordy's own synth too.
        { "Off (MIDI Only)", Waveform::sine,   0.001f,0.00f, 1.00f, 0.02f, 6000.0f, 0.00f },
    };
    return presets;
}

juce::StringArray synthPresetNames()
{
    juce::StringArray names;
    for (const auto& p : synthPresets())
        names.add (p.name);
    return names;
}

juce::StringArray soundOptionNames()
{
    juce::StringArray names;
    names.add ("Piano");            // kPianoSoundIndex (0): bundled SoundFont
    names.addArray (synthPresetNames()); // 1..N: oscillator presets
    return names;
}

namespace
{
// PolyBLEP correction removes most of the aliasing from naive saw/square.
double polyBlep (double t, double dt)
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0;
    }
    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}
} // namespace

bool SynthVoice::canPlaySound (juce::SynthesiserSound* s)
{
    return dynamic_cast<SynthSound*> (s) != nullptr;
}

void SynthVoice::startNote (int midiNote, float velocity, juce::SynthesiserSound*, int)
{
    const auto& all = synthPresets();
    // The "voice" param indexes soundOptionNames(): 0 = Piano (handled by the
    // SoundFont synth, not here), 1..N = oscillator presets. Shift by one.
    int idx = presetParam != nullptr ? (int) presetParam->load() : 0;
    idx = juce::jlimit (0, (int) all.size() - 1, idx - 1);
    preset = all[(size_t) idx];

    phase = 0.0;
    velocityGain = juce::jlimit (0.0f, 1.0f, velocity);

    const double freq = juce::MidiMessage::getMidiNoteInHertz (midiNote);
    phaseInc = freq / getSampleRate();

    // One-pole lowpass coefficient from the preset cutoff.
    const double x = std::exp (-2.0 * juce::MathConstants<double>::pi * preset.cutoffHz / getSampleRate());
    lpCoeff = (float) (1.0 - x);
    lpState = 0.0f;

    adsr.setSampleRate (getSampleRate());
    adsr.setParameters ({ preset.attack, preset.decay, preset.sustain, preset.release });
    adsr.noteOn();
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
    }
    else
    {
        adsr.reset();
        clearCurrentNote();
        phaseInc = 0.0;
    }
}

float SynthVoice::nextOscSample()
{
    const double t = phase;
    const double dt = phaseInc;
    float value = 0.0f;

    switch (preset.wave)
    {
        case Waveform::sine:
            value = (float) std::sin (t * juce::MathConstants<double>::twoPi);
            break;
        case Waveform::triangle:
            // Naive triangle: few harmonics, negligible aliasing.
            value = (float) (2.0 * std::abs (2.0 * t - 1.0) - 1.0);
            break;
        case Waveform::saw:
            value = (float) (2.0 * t - 1.0);
            value -= (float) polyBlep (t, dt);
            break;
        case Waveform::square:
            value = t < 0.5 ? 1.0f : -1.0f;
            value += (float) polyBlep (t, dt);
            value -= (float) polyBlep (std::fmod (t + 0.5, 1.0), dt);
            break;
    }

    phase += phaseInc;
    if (phase >= 1.0)
        phase -= 1.0;

    return value;
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (phaseInc == 0.0)
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float osc = nextOscSample();
        lpState += lpCoeff * (osc - lpState); // one-pole lowpass
        const float env = adsr.getNextSample();
        const float value = lpState * env * velocityGain * preset.level;

        for (int ch = 0; ch < output.getNumChannels(); ++ch)
            output.addSample (ch, startSample + sample, value);

        if (! adsr.isActive())
        {
            clearCurrentNote();
            phaseInc = 0.0;
            break;
        }
    }
}

void configureSynth (juce::Synthesiser& synth, std::atomic<float>* presetParam, int numVoices)
{
    synth.clearVoices();
    synth.clearSounds();
    for (int i = 0; i < numVoices; ++i)
    {
        auto* v = new SynthVoice();
        v->setPresetParam (presetParam);
        synth.addVoice (v);
    }
    synth.addSound (new SynthSound());
}

} // namespace chordy

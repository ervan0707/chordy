#include "SoundFontSynth.h"

#include <BinaryData.h>

#define TSF_IMPLEMENTATION
#include "tsf.h"

namespace chordy
{

namespace
{
// Enough for stacked chords plus their release tails across fast retriggers.
constexpr int kMaxVoices = 48;
} // namespace

SoundFontSynth::~SoundFontSynth()
{
    if (sf != nullptr)
        tsf_close (sf);
}

void SoundFontSynth::prepare (double sampleRate, int maxBlock)
{
    if (sf == nullptr)
    {
        sf = tsf_load_memory (BinaryData::UprightPianoKWsmall_sf2,
                              BinaryData::UprightPianoKWsmall_sf2Size);
        if (sf != nullptr)
        {
            pianoPreset = juce::jlimit (0, juce::jmax (0, tsf_get_presetcount (sf) - 1), 0);
            tsf_set_max_voices (sf, kMaxVoices);
        }
    }

    if (sf != nullptr && sampleRate != preparedSampleRate)
    {
        // -9 dB headroom: a full-velocity 4-note chord peaks ~0.73 (0 dB clips at
        // ~2.0), so stacked chords / overlapping release tails stay below 0 dBFS.
        tsf_set_output (sf, TSF_STEREO_INTERLEAVED, (int) sampleRate, -9.0f);
        preparedSampleRate = sampleRate;
    }

    scratch.assign ((size_t) juce::jmax (1, maxBlock) * 2, 0.0f);

    allNotesOff();
}

void SoundFontSynth::allNotesOff()
{
    if (sf != nullptr)
        tsf_note_off_all (sf);
}

void SoundFontSynth::renderChunk (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    const int cap = (int) (scratch.size() / 2); // max interleaved frames per pass
    const int numCh = output.getNumChannels();

    int done = 0;
    while (done < numSamples)
    {
        const int n = juce::jmin (numSamples - done, cap);
        tsf_render_float (sf, scratch.data(), n, 0 /* overwrite scratch */);

        for (int i = 0; i < n; ++i)
        {
            const float l = scratch[(size_t) (2 * i)];
            const float r = scratch[(size_t) (2 * i + 1)];
            const int dst = startSample + done + i;

            if (numCh >= 2)
            {
                output.addSample (0, dst, l);
                output.addSample (1, dst, r);
            }
            else if (numCh == 1)
            {
                output.addSample (0, dst, 0.5f * (l + r));
            }
        }
        done += n;
    }
}

void SoundFontSynth::renderBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi, int numSamples)
{
    if (sf == nullptr || numSamples <= 0)
        return;

    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, numSamples, meta.samplePosition);
        if (evPos > pos)
        {
            renderChunk (output, pos, evPos - pos);
            pos = evPos;
        }

        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
            tsf_note_on (sf, pianoPreset, msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            tsf_note_off (sf, pianoPreset, msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            tsf_note_off_all (sf);
    }

    if (pos < numSamples)
        renderChunk (output, pos, numSamples - pos);
}

} // namespace chordy

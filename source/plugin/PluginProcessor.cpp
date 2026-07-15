#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace chordy
{

namespace
{
constexpr int kOutputChannel = 1; // MIDI channel for generated chords
constexpr juce::uint8 kDefaultVelocity = 100;
} // namespace

ChordyAudioProcessor::ChordyAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", makeLayout())
{
    keyParam = apvts.getRawParameterValue ("key");
    scaleParam = apvts.getRawParameterValue ("scale");
    octaveParam = apvts.getRawParameterValue ("octave");
    inversionParam = apvts.getRawParameterValue ("inversion");
    voiceParam = apvts.getRawParameterValue ("voice");
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordyAudioProcessor::makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray keys;
    for (int pc = 0; pc < 12; ++pc)
        keys.add (pitchClassName (pc));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", keys, 0));

    StringArray scales;
    for (auto s : allScales())
        scales.add (nameFor (s));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scales, 0));

    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octave", -2, 2, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "inversion", 1 }, "Inversion", 0, 3, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "voice", 1 }, "Sound",
                                                        soundOptionNames(), kPianoSoundIndex));

    return layout;
}

GridConfig ChordyAudioProcessor::buildConfig() const
{
    GridConfig cfg;
    cfg.keyPitchClass = (int) keyParam->load();
    cfg.scale = allScales()[(size_t) scaleParam->load()];
    cfg.octaveShift = (int) octaveParam->load();
    cfg.inversion = (int) inversionParam->load();
    return cfg;
}

void ChordyAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    configureSynth (synth, voiceParam);
    synth.setCurrentPlaybackSampleRate (sampleRate);
    piano.prepare (sampleRate, samplesPerBlock);
    for (auto& n : activeNotes)
        n.clear();
}

juce::StringArray ChordyAudioProcessor::getMidiOutputNames() const
{
    juce::StringArray names;
    names.add ("Off (built-in synth only)");
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        names.add (d.name);
    return names;
}

int ChordyAudioProcessor::getCurrentMidiOutputIndex() const
{
    if (midiOutIdentifier.isEmpty())
        return 0;
    const auto devices = juce::MidiOutput::getAvailableDevices();
    for (int i = 0; i < devices.size(); ++i)
        if (devices[i].identifier == midiOutIdentifier)
            return i + 1;
    return 0;
}

void ChordyAudioProcessor::setMidiOutputByIndex (int index)
{
    const auto devices = juce::MidiOutput::getAvailableDevices();
    if (index >= 1 && index <= devices.size())
        openMidiOutput (devices[index - 1].identifier);
    else
        openMidiOutput ({});
}

void ChordyAudioProcessor::openMidiOutput (const juce::String& identifier)
{
    std::unique_ptr<juce::MidiOutput> newOut;
    if (identifier.isNotEmpty())
    {
        newOut = juce::MidiOutput::openDevice (identifier);
        if (newOut != nullptr)
            newOut->startBackgroundThread();
    }

    const juce::SpinLock::ScopedLockType sl (midiOutLock);
    midiOut = std::move (newOut);
    midiOutIdentifier = (midiOut != nullptr) ? identifier : juce::String();
}

bool ChordyAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ChordyAudioProcessor::publishMapping()
{
    const juce::SpinLock::ScopedLockType sl (mappingLock);
    audioMapping = editMapping;
}

void ChordyAudioProcessor::triggerSlotFromUI (int slot, bool on)
{
    uiEvents.push ({ slot, on });
}

void ChordyAudioProcessor::handleTrigger (const GridConfig& cfg, int slot, bool on,
                                          juce::uint8 velocity, juce::MidiBuffer& synthMidi,
                                          juce::MidiBuffer& outMidi, int samplePos)
{
    if (slot < 0 || slot >= kNumSlots)
        return;

    if (on)
    {
        // Retrigger: stop any notes still held for this slot first.
        for (int note : activeNotes[(size_t) slot])
        {
            auto off = juce::MidiMessage::noteOff (kOutputChannel, note);
            synthMidi.addEvent (off, samplePos);
            outMidi.addEvent (off, samplePos);
        }
        activeNotes[(size_t) slot].clear();

        const Chord c = chordForSlot (cfg, slot);
        for (int note : c.notes)
        {
            auto onMsg = juce::MidiMessage::noteOn (kOutputChannel, note, velocity);
            synthMidi.addEvent (onMsg, samplePos);
            outMidi.addEvent (onMsg, samplePos);
        }
        activeNotes[(size_t) slot] = c.notes;
    }
    else
    {
        for (int note : activeNotes[(size_t) slot])
        {
            auto off = juce::MidiMessage::noteOff (kOutputChannel, note);
            synthMidi.addEvent (off, samplePos);
            outMidi.addEvent (off, samplePos);
        }
        activeNotes[(size_t) slot].clear();
    }
}

void ChordyAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const GridConfig cfg = buildConfig();
    const int armed = learnSlot.load();

    juce::MidiBuffer synthMidi; // what the built-in synth plays
    juce::MidiBuffer outMidi;   // what we emit to the host's MIDI output

    // Take a snapshot of the routing map without blocking the audio thread hard.
    MidiMapping routing;
    bool haveRouting = false;
    {
        const juce::SpinLock::ScopedTryLockType sl (mappingLock);
        if (sl.isLocked())
        {
            routing = audioMapping;
            haveRouting = true;
        }
    }

    // 1) Incoming host MIDI (from a controller / the host).
    for (const auto meta : midiMessages)
    {
        const auto msg = meta.getMessage();
        const int samplePos = meta.samplePosition;

        Trigger trigger;
        bool isTrigger = false;
        bool triggerOn = false;
        juce::uint8 velocity = kDefaultVelocity;

        if (msg.isNoteOn())
        {
            trigger = { Trigger::Type::note, msg.getNoteNumber(), msg.getChannel() };
            isTrigger = true;
            triggerOn = true;
            velocity = (juce::uint8) msg.getVelocity();
        }
        else if (msg.isNoteOff())
        {
            trigger = { Trigger::Type::note, msg.getNoteNumber(), msg.getChannel() };
            isTrigger = true;
            triggerOn = false;
        }
        else if (msg.isController())
        {
            trigger = { Trigger::Type::cc, msg.getControllerNumber(), msg.getChannel() };
            isTrigger = true;
            triggerOn = msg.getControllerValue() >= 64;
        }

        // MIDI-learn: capture the first note-on / CC and swallow it.
        if (armed >= 0 && isTrigger && triggerOn)
        {
            learnResults.push ({ trigger, armed });
            learnSlot.store (-1);
            continue;
        }

        // Route mapped triggers to chord slots (message is swallowed on match).
        if (isTrigger && haveRouting)
        {
            if (auto slot = routing.slotFor (trigger))
            {
                handleTrigger (cfg, *slot, triggerOn, velocity, synthMidi, outMidi, samplePos);
                continue;
            }
        }

        // Unmapped: let it play the built-in synth like a normal instrument.
        synthMidi.addEvent (msg, samplePos);
    }

    // 2) Mouse-triggered chords from the editor.
    UiChordEvent ev;
    while (uiEvents.pop (ev))
        handleTrigger (cfg, ev.slot, ev.on, kDefaultVelocity, synthMidi, outMidi, 0);

    // 3) Render the selected sound so the plugin is audible on its own. Index 0
    //    is the bundled-SoundFont piano; the rest are the oscillator presets.
    if ((int) voiceParam->load() == kPianoSoundIndex)
        piano.renderBlock (buffer, synthMidi, buffer.getNumSamples());
    else
        synth.renderNextBlock (buffer, synthMidi, 0, buffer.getNumSamples());

    // 4) Send generated chords to the MIDI output device (e.g. an IAC bus) so
    //    another track can record them, and to the host's MIDI output.
    if (! outMidi.isEmpty())
    {
        const juce::SpinLock::ScopedTryLockType sl (midiOutLock);
        if (sl.isLocked() && midiOut != nullptr)
            midiOut->sendBlockOfMessages (outMidi,
                                          juce::Time::getMillisecondCounterHiRes(),
                                          currentSampleRate);
    }
    midiMessages.swapWith (outMidi);
}

juce::AudioProcessorEditor* ChordyAudioProcessor::createEditor()
{
    return new ChordyAudioProcessorEditor (*this);
}

void ChordyAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("midiMapping", juce::String (editMapping.serialise()), nullptr);
    state.setProperty ("midiOut", midiOutIdentifier, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ChordyAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            const auto mapText = tree.getProperty ("midiMapping", "").toString();
            const auto outId = tree.getProperty ("midiOut", "").toString();
            apvts.replaceState (tree);
            editMapping = MidiMapping::deserialise (mapText.toStdString());
            publishMapping();
            openMidiOutput (outId);
        }
    }
}

} // namespace chordy

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new chordy::ChordyAudioProcessor();
}

#include "PluginProcessor.h"
#include "PluginEditor.h"

GushAudioProcessor::GushAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GUSH_STATE", makeLayout())
{
    for (int i = 0; i < gushgen::kNumParams; ++i)
        rawParams[(size_t) i] = apvts.getRawParameterValue (gushgen::kParamIds[(size_t) i]);

    // Merged preset list: factory bank, then drop-in user banks.
    // A user preset whose name matches an existing one is skipped, so
    // banks never duplicate or shadow built-in sounds.
    for (const auto& p : gushgen::kPresets)
        allPresets.push_back ({ juce::String (p.name), juce::String (p.category), p.v });
    for (auto& up : gushuser::loadUserPresets())
    {
        bool dup = false;
        for (const auto& existing : allPresets)
            if (existing.name.equalsIgnoreCase (up.name)) { dup = true; break; }
        if (! dup)
            allPresets.push_back (std::move (up));
    }

    // Boot on the initial preset, like the prototype (GECS SAW).
    applyPreset (gushgen::kInitialPreset);
}

GushAudioProcessor::~GushAudioProcessor() = default;

void GushAudioProcessor::applyPreset (int index)
{
    index = juce::jlimit (0, (int) allPresets.size() - 1, index);
    currentProgram = index;
    const auto& preset = allPresets[(size_t) index];
    for (int i = 0; i < gushgen::kNumParams; ++i)
    {
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (
                apvts.getParameter (gushgen::kParamIds[(size_t) i])))
        {
            param->setValueNotifyingHost (param->convertTo0to1 (preset.v[(size_t) i]));
        }
    }
}

void GushAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String GushAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= (int) allPresets.size()) return {};
    const auto& p = allPresets[(size_t) index];
    return p.category + ": " + p.name;
}

void GushAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
    fx.prepare (sampleRate, samplesPerBlock);
    arpHeld.clear();
    arpPending.clear();
    arpStepTimer = 0.0;
}

void GushAudioProcessor::releaseResources() {}

bool GushAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void GushAudioProcessor::fillSnapshot()
{
    for (int i = 0; i < gushgen::kNumParams; ++i)
        rawValues[(size_t) i] = rawParams[(size_t) i]->load();
    snapshot.fill (rawValues);
}

void GushAudioProcessor::runArp (int numSamples)
{
    // release gates tick down every block
    for (auto& pr : arpPending) pr.second -= numSamples;
    for (size_t i = 0; i < arpPending.size();)
    {
        if (arpPending[i].second <= 0)
        {
            engine.releaseById (arpPending[i].first);
            arpPending.erase (arpPending.begin() + (long) i);
        }
        else ++i;
    }

    if (! snapshot.arp_on || arpHeld.empty()) { arpStepTimer = 0.0; return; }

    const double stepSamples = (60.0 / snapshot.arp_rate / 2.0) * currentSampleRate; // 8th notes
    if (stepSamples < 1.0) return; // never spin on a zero/degenerate step
    arpStepTimer += numSamples;
    while (arpStepTimer >= stepSamples)
    {
        arpStepTimer -= stepSamples;
        // build sequence: held notes ascending, expanded by octaves (prototype)
        std::vector<int> seq;
        for (int o = 0; o < snapshot.arp_oct; ++o)
            for (int n : arpHeld) seq.push_back (n + o * 12);
        if (seq.empty()) break;
        const int len = (int) seq.size();
        int idx = 0;
        switch (snapshot.arp_pat)
        {
            case 1: idx = len - 1 - (arpIdx % len); break; // down
            case 2: // updown
            {
                const int cyc = std::max (1, len * 2 - 2);
                const int k = arpIdx % cyc;
                idx = k < len ? k : cyc - k;
                break;
            }
            case 3: idx = arpRng.nextInt (len); break; // random
            default: idx = arpIdx % len; break;        // up
        }
        const auto id = engine.noteOnDirect (seq[(size_t) idx], 0.85f, snapshot);
        arpPending.emplace_back (id, (int) (stepSamples * 0.85));
        ++arpIdx;
    }
}

void GushAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    fillSnapshot();

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            if (snapshot.arp_on) arpHeld.insert (msg.getNoteNumber());
            else engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), snapshot);
        }
        else if (msg.isNoteOff())
        {
            if (snapshot.arp_on) arpHeld.erase (msg.getNoteNumber());
            else engine.noteOff (msg.getNoteNumber(), snapshot);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine.panic();
            arpHeld.clear();
            arpPending.clear();
        }
    }

    runArp (buffer.getNumSamples());

    buffer.clear();
    engine.render (buffer, snapshot);
    buffer.applyGain (0.9f); // prototype voiceBus gain
    fx.process (buffer, snapshot);

    // master: volume -> compressor (-12 dB, 4:1, 4 ms / 180 ms)
    buffer.applyGain (snapshot.m_vol);
    masterComp.process (buffer, currentSampleRate, -12.0f, 4.0f, 0.004f, 0.18f, 1.0f);
}

void GushAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("gushProgram", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void GushAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            apvts.replaceState (state);
            if (state.hasProperty ("gushProgram"))
                currentProgram = (int) state.getProperty ("gushProgram");
        }
    }
}

juce::AudioProcessorEditor* GushAudioProcessor::createEditor()
{
    return new GushAudioProcessorEditor (*this);
}

// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GushAudioProcessor();
}

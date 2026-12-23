#include "PluginProcessor.h"
#include "PluginEditor.h"

MonoMarvelProcessor::MonoMarvelProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MONOMARVEL1", createParameterLayout())
{
    apvts.state.setProperty ("presetName", "Init", nullptr);
}

void MonoMarvelProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    hostBend = 0.0f;
}

bool MonoMarvelProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

mm::Params MonoMarvelProcessor::readParams() const
{
    mm::Params p;
    auto ch = [this] (const char* id) { return (int) std::lround (raw (id)); };
    p.masterVolume = raw ("volume") / 10.0f;
    p.tune         = raw ("tune") / 3.0f;
    p.glide        = raw ("glide") / 10.0f;
    p.pitchWheel   = raw ("pitchWheel");
    p.modWheel     = raw ("modWheel");
    p.lfoRate      = raw ("lfoRate");
    p.lfoShape     = ch ("lfoShape");
    p.modOsc       = raw ("modOsc") > 0.5f;
    p.modVcf       = raw ("modVcf") > 0.5f;
    p.oct1 = ch ("oct1"); p.wave1 = ch ("wave1"); p.sync = raw ("sync") > 0.5f;
    p.oct2 = ch ("oct2"); p.wave2 = ch ("wave2");
    p.interval     = raw ("interval") / 7.0f;
    p.mixOsc1 = raw ("mixOsc1") / 10.0f; p.mixOsc2 = raw ("mixOsc2") / 10.0f;
    p.cutoff       = raw ("cutoff");
    p.emphasis     = raw ("emphasis") / 10.0f;
    p.contourAmt   = raw ("contourAmt") / 10.0f;
    p.kbdTrack     = ch ("kbdTrack");
    p.fAttack = raw ("fAttack"); p.fDecay = raw ("fDecay"); p.fSustain = raw ("fSustain") / 10.0f;
    p.lAttack = raw ("lAttack"); p.lDecay = raw ("lDecay"); p.lSustain = raw ("lSustain") / 10.0f;
    p.release      = raw ("release") > 0.5f;
    p.ageYear = raw ("ageYear"); p.masterTuneCents = raw ("masterTune"); p.velocityAmount = raw ("velocity");
    auto& s = p.service;
    s.range1Hz = raw ("svRange1"); s.scale1 = raw ("svScale1"); s.hiEnd1 = raw ("svHiEnd1");
    s.range2Hz = raw ("svRange2"); s.scale2 = raw ("svScale2"); s.hiEnd2 = raw ("svHiEnd2");
    s.kbdSpan = raw ("svKbdScale"); s.filterScale = raw ("svFilterScale"); s.filterFreqHz = raw ("svFilterFreq");
    s.emphasisK = raw ("svEmphasis"); s.vcaBalance = raw ("svVca");
    return p;
}

int MonoMarvelProcessor::mapNote (int n, bool fold)
{
    if (! fold) return n;
    while (n < mm::kLowNote) n += 12;
    while (n > mm::kHighNote) n -= 12;
    return n;
}

void MonoMarvelProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    const bool fold = (int) std::lround (raw ("outOfRange")) == 1;
    engine.setParams (readParams());

    std::vector<float>& scratch = scratchBuffer;
    if ((int) scratch.size() < numSamples) scratch.resize ((size_t) numSamples);
    int pos = 0;
    auto renderUpTo = [&] (int end)
    {
        end = juce::jlimit (pos, numSamples, end);
        if (end > pos) { engine.process (scratch.data() + pos, end - pos); pos = end; }
    };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        renderUpTo (meta.samplePosition);
        if (m.isNoteOn())            engine.noteOn (mapNote (m.getNoteNumber(), fold), m.getVelocity());
        else if (m.isNoteOff())      engine.noteOff (mapNote (m.getNoteNumber(), fold));
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isPitchWheel())   engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isController() && m.getControllerNumber() == 1) engine.setModWheel ((float) m.getControllerValue() / 127.0f);
    }
    renderUpTo (numSamples);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, scratch.data(), numSamples);
}

juce::AudioProcessorEditor* MonoMarvelProcessor::createEditor() { return new MonoMarvelEditor (*this); }

void MonoMarvelProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void MonoMarvelProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ------------------------------------------------------------------ presets
void MonoMarvelProcessor::resetAllToDefault (bool includeOptionsAndService)
{
    for (const auto& s : pid::all())
    {
        const bool extra = pid::isService (s.id) || pid::isOption (s.id);
        if (extra && ! includeOptionsAndService) continue;
        if (auto* p = apvts.getParameter (s.id))
            p->setValueNotifyingHost (p->convertTo0to1 (s.def));
    }
}

void MonoMarvelProcessor::loadFactoryPreset (int index)
{
    index = juce::jlimit (0, numFactoryPresets() - 1, index);
    resetAllToDefault (false);
    const auto& pr = factory::presets[index];
    for (size_t i = 0; i < pr.count; ++i)
        if (auto* p = apvts.getParameter (pr.values[i].id))
            p->setValueNotifyingHost (p->convertTo0to1 (pr.values[i].v));
    setCurrentPresetName (pr.name);
}

juce::File MonoMarvelProcessor::userPresetDir() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PLEXIS Labs").getChildFile ("MonoMarvel-1").getChildFile ("Presets");
}
juce::StringArray MonoMarvelProcessor::userPresetNames() const
{
    juce::StringArray names;
    for (auto& f : userPresetDir().findChildFiles (juce::File::findFiles, false, "*.mm1preset")) names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}
bool MonoMarvelProcessor::saveUserPreset (const juce::String& nameIn)
{
    const auto name = juce::File::createLegalFileName (nameIn.trim());
    if (name.isEmpty()) return false;
    auto dir = userPresetDir();
    if (! dir.createDirectory()) return false;
    auto state = apvts.copyState();
    state.setProperty ("presetName", name, nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (dir.getChildFile (name + ".mm1preset")))
        { setCurrentPresetName (name); return true; }
    return false;
}
bool MonoMarvelProcessor::loadUserPreset (const juce::String& name)
{
    auto f = userPresetDir().getChildFile (name + ".mm1preset");
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName (apvts.state.getType()))
        { apvts.replaceState (juce::ValueTree::fromXml (*xml)); setCurrentPresetName (name); return true; }
    return false;
}

// Plugin entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MonoMarvelProcessor();
}

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
float getParam(juce::AudioProcessorValueTreeState& s, const char* id)
{
    if (auto* p = s.getRawParameterValue(id)) return p->load();
    return 0.0f;
}
}

MiniVitalAudioProcessor::MiniVitalAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int i = 0; i < 12; ++i) synth.addVoice(new SynthVoice(*this));
    synth.addSound(new SynthSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout MiniVitalAudioProcessor::createParameterLayout()
{
    using P = juce::AudioParameterFloat;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p](const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    { p.push_back(std::make_unique<P>(juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(lo, hi, 0.001f, skew), def)); };
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"wave1",1}, "Osc 1 Wave", juce::StringArray{"Sine","Saw","Square","Triangle"}, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"wave2",1}, "Osc 2 Wave", juce::StringArray{"Sine","Saw","Square","Triangle"}, 0));
    add("mix", "Osc Mix", 0.0f, 1.0f, 0.35f);
    add("detune", "Detune", -30.0f, 30.0f, 7.0f);
    add("sub", "Sub", 0.0f, 1.0f, 0.25f);
    add("cutoff", "Cutoff", 80.0f, 18000.0f, 12000.0f, 0.35f);
    add("res", "Resonance", 0.1f, 1.0f, 0.2f);
    add("attack", "Attack", 0.001f, 5.0f, 0.01f, 0.4f);
    add("decay", "Decay", 0.01f, 5.0f, 0.25f, 0.4f);
    add("sustain", "Sustain", 0.0f, 1.0f, 0.75f);
    add("release", "Release", 0.01f, 8.0f, 0.35f, 0.4f);
    add("drive", "Drive", 0.0f, 1.0f, 0.0f);
    add("chorus", "Chorus", 0.0f, 1.0f, 0.0f);
    add("delay", "Delay", 0.0f, 1.0f, 0.0f);
    add("reverb", "Reverb", 0.0f, 1.0f, 0.12f);
    add("master", "Master", 0.0f, 1.0f, 0.8f);
    return { p.begin(), p.end() };
}

void MiniVitalAudioProcessor::prepareToPlay(double sr, int block)
{
    synth.setCurrentPlaybackSampleRate(sr);
    fxBuffer.setSize(2, block);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
    reverb.reset(); reverb.setSampleRate(sr);
    chorus.prepare(spec); chorus.reset(); chorus.setCentreDelay(8.0f); chorus.setDepth(0.25f); chorus.setRate(0.35f);
    delay.prepare(spec); delay.reset(); delay.setMaximumDelayInSamples((int) sr * 2);
}
void MiniVitalAudioProcessor::releaseResources() { synth.allNotesOff(0, false); }
bool MiniVitalAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{ return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

void MiniVitalAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    synth.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());
    const int channels = buffer.getNumChannels();
    const float drive = getParam(parameters, "drive");
    const float chorusAmount = getParam(parameters, "chorus");
    const float delayAmount = getParam(parameters, "delay");
    const float reverbAmount = getParam(parameters, "reverb");
    const float master = getParam(parameters, "master");
    if (chorusAmount > 0.001f) { chorus.setMix(chorusAmount * 0.5f); juce::dsp::AudioBlock<float> b(buffer); chorus.process(juce::dsp::ProcessContextReplacing<float>(b)); }
    if (delayAmount > 0.001f)
    {
        const float delaySamples = (float) getSampleRate() * 0.375f;
        delay.setDelay(delaySamples);
        for (int n = 0; n < buffer.getNumSamples(); ++n)
            for (int c = 0; c < channels; ++c)
            {
                auto* d = buffer.getWritePointer(c); const float in = d[n];
                const float wet = delay.popSample((size_t)c);
                delay.pushSample((size_t)c, in + wet * 0.32f);
                d[n] = in + wet * delayAmount * 0.65f;
            }
    }
    if (reverbAmount > 0.001f)
    {
        juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.35f + reverbAmount * 0.6f; rp.damping = 0.45f; rp.wetLevel = reverbAmount * 0.45f; rp.dryLevel = 1.0f - reverbAmount * 0.2f; rp.width = 1.0f; reverb.setParameters(rp);
        if (channels == 2) reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());
        else reverb.processMono(buffer.getWritePointer(0), buffer.getNumSamples());
    }
    const float gain = juce::Decibels::decibelsToGain(-1.5f) * master;
    for (int c = 0; c < channels; ++c)
    {
        auto* x = buffer.getWritePointer(c);
        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            float v = x[n] * (1.0f + drive * 12.0f);
            if (drive > 0.001f) v = std::tanh(v) / std::tanh(1.0f + drive * 12.0f);
            x[n] = v * gain;
        }
    }
}

float MiniVitalAudioProcessor::SynthVoice::osc(float p, int shape) const
{
    const float x = (float) (p - std::floor(p));
    switch (shape) { case 0: return std::sin(juce::MathConstants<float>::twoPi * x); case 1: return 2.0f*x-1.0f; case 2: return x < 0.5f ? 1.0f : -1.0f; default: return 1.0f - 4.0f * std::abs(x - 0.5f); }
}
void MiniVitalAudioProcessor::SynthVoice::startNote(int note, float vel, juce::SynthesiserSound*, int)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(note); velocityLevel = vel; phase1 = phase2 = subPhase = 0.0; filterStateL = filterStateR = 0.0f;
    envParams.attack = getParam(processor.parameters,"attack"); envParams.decay = getParam(processor.parameters,"decay"); envParams.sustain = getParam(processor.parameters,"sustain"); envParams.release = getParam(processor.parameters,"release");
    adsr.setSampleRate(getSampleRate()); adsr.setParameters(envParams); adsr.noteOn();
}
void MiniVitalAudioProcessor::SynthVoice::stopNote(float, bool tail)
{ if (tail) adsr.noteOff(); else { adsr.reset(); clearCurrentNote(); } }
void MiniVitalAudioProcessor::SynthVoice::renderNextBlock(juce::AudioBuffer<float>& out, int start, int count)
{
    if (!isVoiceActive()) return;
    const double sr = getSampleRate();
    const float mix = getParam(processor.parameters,"mix"), detune = getParam(processor.parameters,"detune");
    const float sub = getParam(processor.parameters,"sub"), cutoff = getParam(processor.parameters,"cutoff"), resonance = getParam(processor.parameters,"res");
    const int w1 = (int)getParam(processor.parameters,"wave1"), w2 = (int)getParam(processor.parameters,"wave2");
    const float coeff = 1.0f - std::exp(-juce::MathConstants<float>::twoPi * cutoff / (float)sr);
    const float osc2Gain = mix;
    for (int i=0;i<count;++i)
    {
        const float a = osc(phase1,w1), b = osc(phase2,w2), s = osc(subPhase,0);
        float sample = (a*(1.0f-osc2Gain) + b*osc2Gain + s*sub*0.7f) * 0.55f;
        const float env = adsr.getNextSample();
        const float resonanceBoost = 1.0f + resonance * 0.25f;
        filterStateL += coeff * (sample * env * velocityLevel * resonanceBoost - filterStateL);
        filterStateR += coeff * (sample * env * velocityLevel * resonanceBoost - filterStateR);
        const float valueL = filterStateL, valueR = filterStateR;
        const double f1 = frequency / sr, f2 = frequency * std::pow(2.0, detune/1200.0) / sr, fs = (frequency*0.5) / sr;
        phase1 += f1; phase2 += f2; subPhase += fs;
        if (phase1>=1.0) phase1-=1.0; if (phase2>=1.0) phase2-=1.0; if (subPhase>=1.0) subPhase-=1.0;
        for (int c=0;c<out.getNumChannels();++c) out.addSample(c,start+i,c==0?valueL:valueR);
    }
    if (!adsr.isActive()) clearCurrentNote();
}

juce::StringArray MiniVitalAudioProcessor::getPresetNames()
{ return {"Neon Supersaw", "Velvet Pad", "Glass Pluck", "Reese Bass", "Deep Sub", "Digital Bells", "Retro Lead", "Soft Keys", "Air Choir", "Pulse Arp"}; }
void MiniVitalAudioProcessor::loadPreset(int i)
{
    struct V { float mix,detune,sub,cut,res,a,d,s,r,drive,chorus,delay,reverb; };
    static const V presets[] = {
        {.62f,13,.08f,11500,.18f,.02f,.35f,.82f,.35f,.08f,.22f,.12f,.25f},
        {.48f,8,.12f,5200,.22f,.8f,2.4f,.78f,3.8f,.0f,.35f,.12f,.62f},
        {.28f,4,.0f,9000,.2f,.005f,.42f,.0f,.55f,.08f,.12f,.22f,.18f},
        {.72f,17,.4f,1800,.32f,.015f,.5f,.9f,.3f,.28f,.12f,.08f,.12f},
        {.05f,0,.95f,650,.12f,.01f,.3f,.95f,.25f,.12f,0.f,0.f,.04f},
        {.5f,5,.0f,14000,.12f,.01f,1.2f,.15f,2.5f,.0f,.42f,.2f,.55f},
        {.55f,9,.0f,7200,.28f,.01f,.22f,.72f,.22f,.12f,.1f,.15f,.2f},
        {.2f,2,.0f,4800,.12f,.015f,.8f,.5f,1.4f,.0f,.08f,.08f,.2f},
        {.55f,11,.05f,8500,.16f,1.1f,2.0f,.9f,4.0f,.0f,.28f,.08f,.72f},
        {.45f,7,.0f,10500,.25f,.005f,.18f,.35f,.15f,.1f,.18f,.28f,.2f}
    };
    const auto v = presets[juce::jlimit(0,9,i)];
    const std::pair<const char*,float> vals[]={{"mix",v.mix},{"detune",v.detune},{"sub",v.sub},{"cutoff",v.cut},{"res",v.res},{"attack",v.a},{"decay",v.d},{"sustain",v.s},{"release",v.r},{"drive",v.drive},{"chorus",v.chorus},{"delay",v.delay},{"reverb",v.reverb}};
    for (auto [id,value] : vals) if (auto* p=parameters.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(value));
    if (auto* p=parameters.getParameter("wave1")) p->setValueNotifyingHost(p->convertTo0to1(i==4?0.0f:(i==2||i==5?0.0f:1.0f)));
    if (auto* p=parameters.getParameter("wave2")) p->setValueNotifyingHost(p->convertTo0to1(i==3?1.0f:(i==9?2.0f:0.0f)));
}
void MiniVitalAudioProcessor::getStateInformation(juce::MemoryBlock& dest) { auto s=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(s.createXml()); copyXmlToBinary(*xml,dest); }
void MiniVitalAudioProcessor::setStateInformation(const void* data,int size) { std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorEditor* MiniVitalAudioProcessor::createEditor() { return new MiniVitalAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MiniVitalAudioProcessor(); }

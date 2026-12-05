#pragma once
#include <JuceHeader.h>

class MiniVitalAudioProcessor : public juce::AudioProcessor
{
public:
    MiniVitalAudioProcessor();
    ~MiniVitalAudioProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "mini vital"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void loadPreset(int index);
    static juce::StringArray getPresetNames();

private:
    class SynthSound : public juce::SynthesiserSound
    {
    public:
        bool appliesToNote(int) override { return true; }
        bool appliesToChannel(int) override { return true; }
    };
    class SynthVoice : public juce::SynthesiserVoice
    {
    public:
        explicit SynthVoice(MiniVitalAudioProcessor& p) : processor(p) {}
        bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<SynthSound*>(s) != nullptr; }
        void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
        void stopNote(float velocity, bool allowTailOff) override;
        void pitchWheelMoved(int) override {}
        void controllerMoved(int, int) override {}
        void renderNextBlock(juce::AudioBuffer<float>&, int startSample, int numSamples) override;
    private:
        float osc(float phase, int shape) const;
        MiniVitalAudioProcessor& processor;
        juce::ADSR adsr;
        juce::ADSR::Parameters envParams;
        double phase1 = 0.0, phase2 = 0.0, subPhase = 0.0;
        float currentLevel = 0.0f;
        float filterStateL = 0.0f, filterStateR = 0.0f;
        float velocityLevel = 0.0f;
        double frequency = 440.0;
    };

    juce::Synthesiser synth;
    juce::dsp::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 192000 };
    juce::AudioBuffer<float> fxBuffer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiniVitalAudioProcessor)
};

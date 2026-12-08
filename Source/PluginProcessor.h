#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class AetherPhaseAudioProcessor : public juce::AudioProcessor
{
public:
    AetherPhaseAudioProcessor();
    ~AetherPhaseAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Lock-free oscilloscope ring buffer for the CRT UI
    static constexpr int scopeSize = 512;
    void copyScopeData(std::array<float, scopeSize>& leftOut,
                       std::array<float, scopeSize>& rightOut) const noexcept;

    float getOutputRms() const noexcept { return currentRms.load(std::memory_order_relaxed); }
    int getActiveVoiceCount() const noexcept { return activeVoices.load(std::memory_order_relaxed); }

    // Parameter IDs
    static constexpr const char* paramDeltaHz   = "deltaHz";
    static constexpr const char* paramMode      = "binauralMode"; // 0 = Centered, 1 = Base
    static constexpr const char* paramRefA4     = "refA4";
    static constexpr const char* paramAttack    = "attack";
    static constexpr const char* paramDecay     = "decay";
    static constexpr const char* paramSustain   = "sustain";
    static constexpr const char* paramRelease   = "release";
    static constexpr const char* paramNoise     = "noiseFloor";
    static constexpr const char* paramMasterVol = "masterVol";

private:
    juce::Synthesiser synth;

    std::atomic<float>* deltaParam   = nullptr;
    std::atomic<float>* modeParam    = nullptr;
    std::atomic<float>* refA4Param   = nullptr;
    std::atomic<float>* attackParam  = nullptr;
    std::atomic<float>* decayParam   = nullptr;
    std::atomic<float>* sustainParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* noiseParam   = nullptr;
    std::atomic<float>* masterParam  = nullptr;

    juce::SmoothedValue<float> smoothedMaster { 0.6f };
    juce::SmoothedValue<float> smoothedNoise  { 0.0f };

    // Stereo decorrelated brown noise state
    juce::Random rng;
    float brownL = 0.0f;
    float brownR = 0.0f;

    // Oscilloscope buffer
    std::array<float, scopeSize> scopeL {};
    std::array<float, scopeSize> scopeR {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<float> currentRms { 0.0f };
    std::atomic<int> activeVoices { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AetherPhaseAudioProcessor)
};

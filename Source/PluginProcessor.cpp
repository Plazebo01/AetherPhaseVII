#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    struct BinauralSound : public juce::SynthesiserSound
    {
        bool appliesToNote(int) override { return true; }
        bool appliesToChannel(int) override { return true; }
    };

    class BinauralVoice : public juce::SynthesiserVoice
    {
    public:
        BinauralVoice(std::atomic<float>* deltaP,
                      std::atomic<float>* modeP,
                      std::atomic<float>* refA4P)
            : deltaParam(deltaP), modeParam(modeP), refA4Param(refA4P)
        {
        }

        bool canPlaySound(juce::SynthesiserSound* sound) override
        {
            return dynamic_cast<BinauralSound*>(sound) != nullptr;
        }

        void setSampleRateAndEnvelope(double sr, const juce::ADSR::Parameters& params)
        {
            adsr.setSampleRate(sr);
            adsr.setParameters(params);
            smoothedDelta.reset(sr, 0.025);
            smoothedRefA4.reset(sr, 0.025);
        }

        void updateEnvelope(const juce::ADSR::Parameters& params)
        {
            adsr.setParameters(params);
        }

        void startNote(int midiNoteNumber, float velocity,
                       juce::SynthesiserSound*, int currentPitchWheelPosition) override
        {
            currentMidiNote = midiNoteNumber;
            noteVelocity = velocity;
            pitchBendSemitones = ((currentPitchWheelPosition - 8192) / 8192.0) * 2.0;

            phaseL = 0.0;
            phaseR = 0.0;

            if (deltaParam != nullptr) smoothedDelta.setCurrentAndTargetValue(deltaParam->load());
            if (refA4Param != nullptr) smoothedRefA4.setCurrentAndTargetValue(refA4Param->load());

            adsr.noteOn();
        }

        void stopNote(float, bool allowTailOff) override
        {
            if (allowTailOff)
            {
                adsr.noteOff();
            }
            else
            {
                adsr.reset();
                clearCurrentNote();
            }
        }

        void pitchWheelMoved(int newPitchWheelValue) override
        {
            pitchBendSemitones = ((newPitchWheelValue - 8192) / 8192.0) * 2.0;
        }

        void controllerMoved(int, int) override {}

        void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                             int startSample, int numSamples) override
        {
            if (!isVoiceActive())
                return;

            const double sr = getSampleRate();
            if (sr <= 0.0)
                return;

            const float targetDelta = deltaParam ? deltaParam->load() : 7.0f;
            const float targetA4    = refA4Param ? refA4Param->load() : 440.0f;
            const bool isBaseMode   = modeParam && (modeParam->load() >= 0.5f);

            smoothedDelta.setTargetValue(targetDelta);
            smoothedRefA4.setTargetValue(targetA4);

            const double semitoneOffset = (static_cast<double>(currentMidiNote) - 69.0) + pitchBendSemitones;
            const double pitchRatio = std::pow(2.0, semitoneOffset / 12.0);
            constexpr double twoPi = juce::MathConstants<double>::twoPi;

            const int numCh = outputBuffer.getNumChannels();
            auto* outL = outputBuffer.getWritePointer(0);
            auto* outR = (numCh > 1) ? outputBuffer.getWritePointer(1) : nullptr;

            for (int i = 0; i < numSamples; ++i)
            {
                const float env = adsr.getNextSample();
                if (!adsr.isActive())
                {
                    clearCurrentNote();
                    break;
                }

                const double delta = static_cast<double>(smoothedDelta.getNextValue());
                const double refA4 = static_cast<double>(smoothedRefA4.getNextValue());
                const double f0 = refA4 * pitchRatio;

                const double fL = std::max(1.0, isBaseMode ? f0 : (f0 - delta * 0.5));
                const double fR = std::max(1.0, isBaseMode ? (f0 + delta) : (f0 + delta * 0.5));

                const float sampleL = static_cast<float>(std::sin(phaseL)) * env * noteVelocity * 0.22f;
                const float sampleR = static_cast<float>(std::sin(phaseR)) * env * noteVelocity * 0.22f;

                phaseL += twoPi * fL / sr;
                phaseR += twoPi * fR / sr;

                if (phaseL >= twoPi) phaseL -= twoPi;
                if (phaseR >= twoPi) phaseR -= twoPi;

                const int idx = startSample + i;
                outL[idx] += sampleL;
                if (outR != nullptr)
                    outR[idx] += sampleR;
            }
        }

    private:
        std::atomic<float>* deltaParam = nullptr;
        std::atomic<float>* modeParam  = nullptr;
        std::atomic<float>* refA4Param = nullptr;

        juce::ADSR adsr;
        juce::SmoothedValue<float> smoothedDelta { 7.0f };
        juce::SmoothedValue<float> smoothedRefA4 { 440.0f };

        int currentMidiNote = 60;
        float noteVelocity = 0.0f;
        double pitchBendSemitones = 0.0;
        double phaseL = 0.0;
        double phaseR = 0.0;
    };
}

AetherPhaseAudioProcessor::AetherPhaseAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    deltaParam   = apvts.getRawParameterValue(paramDeltaHz);
    modeParam    = apvts.getRawParameterValue(paramMode);
    refA4Param   = apvts.getRawParameterValue(paramRefA4);
    attackParam  = apvts.getRawParameterValue(paramAttack);
    decayParam   = apvts.getRawParameterValue(paramDecay);
    sustainParam = apvts.getRawParameterValue(paramSustain);
    releaseParam = apvts.getRawParameterValue(paramRelease);
    noiseParam   = apvts.getRawParameterValue(paramNoise);
    masterParam  = apvts.getRawParameterValue(paramMasterVol);

    synth.addSound(new BinauralSound());
    for (int i = 0; i < 16; ++i)
        synth.addVoice(new BinauralVoice(deltaParam, modeParam, refA4Param));
}

juce::AudioProcessorValueTreeState::ParameterLayout AetherPhaseAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramDeltaHz, 1 },
        "Delta Separation (Hz)",
        juce::NormalisableRange<float>(0.0f, 40.0f, 0.1f, 0.65f),
        7.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { paramMode, 1 },
        "Binaural Mode",
        juce::StringArray { "Centered (f - d/2 | f + d/2)", "Base (f | f + d)" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramRefA4, 1 },
        "A4 Reference",
        juce::NormalisableRange<float>(415.0f, 466.0f, 0.1f),
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramAttack, 1 },
        "Attack",
        juce::NormalisableRange<float>(0.005f, 4.0f, 0.001f, 0.45f),
        0.08f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramDecay, 1 },
        "Decay",
        juce::NormalisableRange<float>(0.01f, 4.0f, 0.001f, 0.45f),
        0.35f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramSustain, 1 },
        "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.85f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramRelease, 1 },
        "Release",
        juce::NormalisableRange<float>(0.02f, 8.0f, 0.005f, 0.45f),
        1.40f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramNoise, 1 },
        "Aether Floor",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { paramMasterVol, 1 },
        "Master Output",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.70f));

    return { params.begin(), params.end() };
}

void AetherPhaseAudioProcessor::prepareToPlay(double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);

    juce::ADSR::Parameters adsrParams {
        attackParam->load(),
        decayParam->load(),
        sustainParam->load(),
        releaseParam->load()
    };

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* v = dynamic_cast<BinauralVoice*>(synth.getVoice(i)))
            v->setSampleRateAndEnvelope(sampleRate, adsrParams);
    }

    smoothedMaster.reset(sampleRate, 0.02);
    smoothedNoise.reset(sampleRate, 0.03);
    smoothedMaster.setCurrentAndTargetValue(masterParam->load());
    smoothedNoise.setCurrentAndTargetValue(noiseParam->load());

    brownL = 0.0f;
    brownR = 0.0f;
}

void AetherPhaseAudioProcessor::releaseResources() {}

bool AetherPhaseAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AetherPhaseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    juce::ADSR::Parameters adsrParams {
        attackParam->load(),
        decayParam->load(),
        sustainParam->load(),
        releaseParam->load()
    };

    int playingCount = 0;
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* v = dynamic_cast<BinauralVoice*>(synth.getVoice(i)))
        {
            v->updateEnvelope(adsrParams);
            if (v->isVoiceActive())
                ++playingCount;
        }
    }
    activeVoices.store(playingCount, std::memory_order_relaxed);

    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    smoothedMaster.setTargetValue(masterParam->load());
    smoothedNoise.setTargetValue(noiseParam->load());

    const int numSamples = buffer.getNumSamples();
    auto* chL = buffer.getWritePointer(0);
    auto* chR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer(1) : nullptr;

    float sumSq = 0.0f;
    int writeIdx = scopeWritePos.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        const float master = smoothedMaster.getNextValue();
        const float nAmt   = smoothedNoise.getNextValue() * 0.055f;

        // Soft stereo brown noise bed (optional analog atmosphere)
        if (nAmt > 0.00001f)
        {
            const float wL = rng.nextFloat() * 2.0f - 1.0f;
            const float wR = rng.nextFloat() * 2.0f - 1.0f;
            brownL = (brownL + 0.02f * wL) / 1.02f;
            brownR = (brownR + 0.02f * wR) / 1.02f;
            chL[i] += brownL * nAmt * 3.5f;
            if (chR != nullptr)
                chR[i] += brownR * nAmt * 3.5f;
        }

        // Gentle soft-clipper to prevent digital overs on dense chords
        const float outL = std::tanh(chL[i] * master);
        const float outR = chR ? std::tanh(chR[i] * master) : outL;

        chL[i] = outL;
        if (chR != nullptr)
            chR[i] = outR;

        sumSq += 0.5f * (outL * outL + outR * outR);

        // Decimate slightly (every 2nd sample) for clear low-frequency wave visibility
        if ((i & 1) == 0)
        {
            scopeL[static_cast<size_t>(writeIdx)] = outL;
            scopeR[static_cast<size_t>(writeIdx)] = outR;
            writeIdx = (writeIdx + 1) % scopeSize;
        }
    }

    scopeWritePos.store(writeIdx, std::memory_order_release);
    const float rms = (numSamples > 0) ? std::sqrt(sumSq / static_cast<float>(numSamples)) : 0.0f;
    currentRms.store(rms, std::memory_order_relaxed);
}

void AetherPhaseAudioProcessor::copyScopeData(std::array<float, scopeSize>& leftOut,
                                              std::array<float, scopeSize>& rightOut) const noexcept
{
    const int head = scopeWritePos.load(std::memory_order_acquire);
    for (int i = 0; i < scopeSize; ++i)
    {
        const int idx = (head + i) % scopeSize;
        leftOut[static_cast<size_t>(i)]  = scopeL[static_cast<size_t>(idx)];
        rightOut[static_cast<size_t>(i)] = scopeR[static_cast<size_t>(idx)];
    }
}

void AetherPhaseAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AetherPhaseAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* AetherPhaseAudioProcessor::createEditor()
{
    return new AetherPhaseAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AetherPhaseAudioProcessor();
}

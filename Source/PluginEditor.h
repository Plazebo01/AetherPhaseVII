#pragma once

#include "PluginProcessor.h"
#include "GothicSciFiLookAndFeel.h"
#include <array>

class AetherPhaseAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit AetherPhaseAudioProcessorEditor(AetherPhaseAudioProcessor&);
    ~AetherPhaseAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    void drawRackChassis(juce::Graphics& g);
    void drawGothicArch(juce::Graphics& g, juce::Rectangle<float> area, float archHeight,
                        juce::Colour strokeCol, float strokeWidth) const;
    void drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> crtArea);
    void drawPilotLamp(juce::Graphics& g, juce::Point<float> centre, float radius);
    void drawScrew(juce::Graphics& g, juce::Point<float> centre, float radius) const;

    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& text,
                   const juce::String& suffix = {});

    AetherPhaseAudioProcessor& audioProcessor;
    GothicSciFiLookAndFeel gothicLnf;

    // Rotary controls
    juce::Slider deltaSlider, refA4Slider;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Slider noiseSlider, masterSlider;

    juce::Label deltaLabel, refA4Label;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel;
    juce::Label noiseLabel, masterLabel;

    // Switches & quick preset buttons
    juce::TextButton modeCenteredBtn { "CENTERED" };
    juce::TextButton modeBaseBtn     { "BASE +d" };
    juce::TextButton tune440Btn      { "440 Hz" };
    juce::TextButton tune432Btn      { "432 Hz" };

    juce::TextButton presetDeltaBtn  { "4.5 DELTA" };
    juce::TextButton presetThetaBtn  { "6.0 THETA" };
    juce::TextButton presetGaiaBtn   { "7.0 GAIA" };
    juce::TextButton presetAlphaBtn  { "10.0 ALPHA" };
    juce::TextButton presetBetaBtn   { "14.0 BETA" };

    // APVTS attachments
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttach> deltaAttach, refA4Attach;
    std::unique_ptr<SliderAttach> attackAttach, decayAttach, sustainAttach, releaseAttach;
    std::unique_ptr<SliderAttach> noiseAttach, masterAttach;

    // Cached oscilloscope buffers
    std::array<float, AetherPhaseAudioProcessor::scopeSize> scopeL {};
    std::array<float, AetherPhaseAudioProcessor::scopeSize> scopeR {};
    float smoothedLampGlow = 0.0f;

    juce::Rectangle<float> crtBounds;
    juce::Point<float> pilotCentre;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AetherPhaseAudioProcessorEditor)
};

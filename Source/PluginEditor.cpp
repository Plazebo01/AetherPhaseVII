#include "PluginEditor.h"
#include <cmath>

AetherPhaseAudioProcessorEditor::AetherPhaseAudioProcessorEditor(AetherPhaseAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&gothicLnf);
    setSize(880, 390);

    setupKnob(deltaSlider,   deltaLabel,   "DELTA PHASE", " Hz");
    setupKnob(refA4Slider,   refA4Label,   "A4 TUNING",   " Hz");
    setupKnob(attackSlider,  attackLabel,  "ATTACK",      " s");
    setupKnob(decaySlider,   decayLabel,   "DECAY",       " s");
    setupKnob(sustainSlider, sustainLabel, "SUSTAIN",     "");
    setupKnob(releaseSlider, releaseLabel, "RELEASE",     " s");
    setupKnob(noiseSlider,   noiseLabel,   "AETHER FLOOR","");
    setupKnob(masterSlider,  masterLabel,  "OUTPUT",      "");

    auto& apvts = audioProcessor.apvts;
    deltaAttach   = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramDeltaHz,   deltaSlider);
    refA4Attach   = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramRefA4,     refA4Slider);
    attackAttach  = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramAttack,    attackSlider);
    decayAttach   = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramDecay,     decaySlider);
    sustainAttach = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramSustain,   sustainSlider);
    releaseAttach = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramRelease,   releaseSlider);
    noiseAttach   = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramNoise,     noiseSlider);
    masterAttach  = std::make_unique<SliderAttach>(apvts, AetherPhaseAudioProcessor::paramMasterVol, masterSlider);

    // Mode buttons (Centered vs Base)
    auto setModeParam = [this](float val)
    {
        if (auto* param = audioProcessor.apvts.getParameter(AetherPhaseAudioProcessor::paramMode))
            param->setValueNotifyingHost(val);
    };
    modeCenteredBtn.onClick = [setModeParam] { setModeParam(0.0f); };
    modeBaseBtn.onClick     = [setModeParam] { setModeParam(1.0f); };

    // Quick A4 tuning buttons
    auto setA4 = [this](float hz)
    {
        if (auto* param = audioProcessor.apvts.getParameter(AetherPhaseAudioProcessor::paramRefA4))
            param->setValueNotifyingHost(param->convertTo0to1(hz));
    };
    tune440Btn.onClick = [setA4] { setA4(440.0f); };
    tune432Btn.onClick = [setA4] { setA4(432.0f); };

    // Quick brainwave Δ presets
    auto setDelta = [this](float hz)
    {
        if (auto* param = audioProcessor.apvts.getParameter(AetherPhaseAudioProcessor::paramDeltaHz))
            param->setValueNotifyingHost(param->convertTo0to1(hz));
    };
    presetDeltaBtn.onClick = [setDelta] { setDelta(4.5f); };
    presetThetaBtn.onClick = [setDelta] { setDelta(6.0f); };
    presetGaiaBtn.onClick  = [setDelta] { setDelta(7.0f); };
    presetAlphaBtn.onClick = [setDelta] { setDelta(10.0f); };
    presetBetaBtn.onClick  = [setDelta] { setDelta(14.0f); };

    for (auto* btn : { &modeCenteredBtn, &modeBaseBtn, &tune440Btn, &tune432Btn,
                       &presetDeltaBtn, &presetThetaBtn, &presetGaiaBtn, &presetAlphaBtn, &presetBetaBtn })
    {
        addAndMakeVisible(*btn);
    }

    startTimerHz(30);
}

AetherPhaseAudioProcessorEditor::~AetherPhaseAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AetherPhaseAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label,
                                                const juce::String& text, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 17);
    if (suffix.isNotEmpty())
        slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, GothicSciFiLookAndFeel::ivoryLabel().withAlpha(0.85f));
    addAndMakeVisible(label);
}

void AetherPhaseAudioProcessorEditor::timerCallback()
{
    audioProcessor.copyScopeData(scopeL, scopeR);

    const float rms = audioProcessor.getOutputRms();
    smoothedLampGlow = smoothedLampGlow * 0.80f + juce::jlimit(0.0f, 1.0f, rms * 3.8f) * 0.20f;

    // Update toggle states to reflect current parameters
    const bool isBase = audioProcessor.apvts.getRawParameterValue(AetherPhaseAudioProcessor::paramMode)->load() >= 0.5f;
    modeCenteredBtn.setToggleState(!isBase, juce::dontSendNotification);
    modeBaseBtn.setToggleState(isBase, juce::dontSendNotification);

    const float a4 = audioProcessor.apvts.getRawParameterValue(AetherPhaseAudioProcessor::paramRefA4)->load();
    tune440Btn.setToggleState(std::abs(a4 - 440.0f) < 0.25f, juce::dontSendNotification);
    tune432Btn.setToggleState(std::abs(a4 - 432.0f) < 0.25f, juce::dontSendNotification);

    const float d = audioProcessor.apvts.getRawParameterValue(AetherPhaseAudioProcessor::paramDeltaHz)->load();
    presetDeltaBtn.setToggleState(std::abs(d - 4.5f)  < 0.15f, juce::dontSendNotification);
    presetThetaBtn.setToggleState(std::abs(d - 6.0f)  < 0.15f, juce::dontSendNotification);
    presetGaiaBtn.setToggleState(std::abs(d - 7.0f)   < 0.15f, juce::dontSendNotification);
    presetAlphaBtn.setToggleState(std::abs(d - 10.0f) < 0.15f, juce::dontSendNotification);
    presetBetaBtn.setToggleState(std::abs(d - 14.0f)  < 0.15f, juce::dontSendNotification);

    repaint();
}

void AetherPhaseAudioProcessorEditor::drawGothicArch(juce::Graphics& g, juce::Rectangle<float> area,
                                                     float archHeight, juce::Colour strokeCol,
                                                     float strokeWidth) const
{
    juce::Path p;
    const float x0 = area.getX();
    const float x1 = area.getRight();
    const float cx = area.getCentreX();
    const float yTop = area.getY();
    const float ySpring = yTop + archHeight;
    const float yBot = area.getBottom();

    p.startNewSubPath(x0, yBot);
    p.lineTo(x0, ySpring);
    p.quadraticTo(x0, yTop + archHeight * 0.22f, cx, yTop);
    p.quadraticTo(x1, yTop + archHeight * 0.22f, x1, ySpring);
    p.lineTo(x1, yBot);
    p.closeSubPath();

    g.setColour(strokeCol);
    g.strokePath(p, juce::PathStrokeType(strokeWidth));
}

void AetherPhaseAudioProcessorEditor::drawScrew(juce::Graphics& g, juce::Point<float> c, float r) const
{
    juce::ColourGradient grad(GothicSciFiLookAndFeel::brassBright(), c.x - r, c.y - r,
                              GothicSciFiLookAndFeel::brassDim().darker(0.55f), c.x + r, c.y + r, false);
    g.setGradientFill(grad);
    g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);
    g.drawLine(c.x - r * 0.65f, c.y - r * 0.35f, c.x + r * 0.65f, c.y + r * 0.35f, 1.5f);
}

void AetherPhaseAudioProcessorEditor::drawPilotLamp(juce::Graphics& g, juce::Point<float> c, float r)
{
    // Brass gothic bezel
    g.setColour(GothicSciFiLookAndFeel::brassDim());
    g.fillEllipse(c.x - r - 3.0f, c.y - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.fillEllipse(c.x - r - 1.0f, c.y - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);

    // Outer ambient bloom
    const float glow = 0.25f + smoothedLampGlow * 0.75f;
    juce::ColourGradient bloom(GothicSciFiLookAndFeel::gothicCrimson().brighter(0.6f).withAlpha(0.45f * glow),
                               c.x, c.y,
                               juce::Colours::transparentBlack, c.x + r * 2.6f, c.y, true);
    g.setGradientFill(bloom);
    g.fillEllipse(c.x - r * 2.6f, c.y - r * 2.6f, r * 5.2f, r * 5.2f);

    // Faceted jewel lamp
    juce::ColourGradient jewel(GothicSciFiLookAndFeel::phosphorAmber().interpolatedWith(juce::Colours::white, 0.35f * glow),
                               c.x - r * 0.3f, c.y - r * 0.3f,
                               GothicSciFiLookAndFeel::gothicCrimson().darker(0.4f),
                               c.x + r, c.y + r, true);
    g.setGradientFill(jewel);
    g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);
}

void AetherPhaseAudioProcessorEditor::drawRackChassis(juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();
    const float earW = 38.0f;

    // 19-inch forged-iron rack ears
    juce::ColourGradient earGrad(juce::Colour(0xff1d1e24), 0.0f, 0.0f,
                                 juce::Colour(0xff0b0c0f), 0.0f, full.getHeight(), false);
    g.setGradientFill(earGrad);
    g.fillRect(0.0f, 0.0f, earW, full.getHeight());
    g.fillRect(full.getWidth() - earW, 0.0f, earW, full.getHeight());

    // Rack mounting slots
    auto drawSlot = [&](float cx, float cy)
    {
        g.setColour(juce::Colour(0xff050507));
        g.fillRoundedRectangle(cx - 9.0f, cy - 5.0f, 18.0f, 10.0f, 5.0f);
        g.setColour(GothicSciFiLookAndFeel::brassDim().withAlpha(0.55f));
        g.drawRoundedRectangle(cx - 9.0f, cy - 5.0f, 18.0f, 10.0f, 5.0f, 1.0f);
    };
    drawSlot(earW * 0.5f, 44.0f);
    drawSlot(earW * 0.5f, full.getHeight() - 44.0f);
    drawSlot(full.getWidth() - earW * 0.5f, 44.0f);
    drawSlot(full.getWidth() - earW * 0.5f, full.getHeight() - 44.0f);

    // Main dark brushed gunmetal faceplate
    const auto face = full.reduced(earW, 0.0f);
    juce::ColourGradient faceGrad(juce::Colour(0xff191a20), face.getTopLeft(),
                                  juce::Colour(0xff0f1014), face.getBottomLeft(), false);
    g.setGradientFill(faceGrad);
    g.fillRect(face);

    // Subtle brushed metal horizontal striations
    g.setColour(juce::Colours::white.withAlpha(0.018f));
    for (int y = 2; y < getHeight(); y += 4)
        g.drawHorizontalLine(y, face.getX(), face.getRight());

    // Double brass outer faceplate frame
    g.setColour(GothicSciFiLookAndFeel::brassDim().withAlpha(0.85f));
    g.drawRect(face.reduced(6.0f), 1.4f);
    g.setColour(GothicSciFiLookAndFeel::brassBright().withAlpha(0.28f));
    g.drawRect(face.reduced(10.0f), 0.8f);

    // Brass corner rivets
    drawScrew(g, { face.getX() + 18.0f, 18.0f }, 5.5f);
    drawScrew(g, { face.getRight() - 18.0f, 18.0f }, 5.5f);
    drawScrew(g, { face.getX() + 18.0f, face.getBottom() - 18.0f }, 5.5f);
    drawScrew(g, { face.getRight() - 18.0f, face.getBottom() - 18.0f }, 5.5f);

    // Header nameplate
    g.setColour(GothicSciFiLookAndFeel::brassBright());
    g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    g.drawText("AETHER-PHASE VII", face.getX() + 34.0f, 13.0f, 260.0f, 22.0f, juce::Justification::centredLeft);

    g.setColour(GothicSciFiLookAndFeel::ivoryLabel().withAlpha(0.55f));
    g.setFont(juce::Font(juce::FontOptions(10.5f)));
    g.drawText("BINAURAL PHASE SYNTHESIZER  //  MK IV · 1974",
               face.getX() + 34.0f, 33.0f, 320.0f, 15.0f, juce::Justification::centredLeft);

    // Divider line below header
    g.setColour(GothicSciFiLookAndFeel::brassDim().withAlpha(0.5f));
    g.drawLine(face.getX() + 24.0f, 52.0f, face.getRight() - 24.0f, 52.0f, 1.0f);

    // Section Gothic Arches (Left: Oscillator/Phase, Right: Envelope/Output)
    const juce::Rectangle<float> leftBay  (face.getX() + 20.0f, 64.0f, 215.0f, 268.0f);
    const juce::Rectangle<float> rightBay (face.getRight() - 285.0f, 64.0f, 265.0f, 268.0f);

    drawGothicArch(g, leftBay,  28.0f, GothicSciFiLookAndFeel::brassDim().withAlpha(0.6f), 1.1f);
    drawGothicArch(g, rightBay, 28.0f, GothicSciFiLookAndFeel::brassDim().withAlpha(0.6f), 1.1f);

    // Bay titles
    g.setColour(GothicSciFiLookAndFeel::brassBright().withAlpha(0.82f));
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText("OSCILLATOR & PHASE", leftBay.getX(), leftBay.getY() + 18.0f, leftBay.getWidth(), 14.0f, juce::Justification::centred);
    g.drawText("ENVELOPE & OUTPUT",  rightBay.getX(), rightBay.getY() + 18.0f, rightBay.getWidth(), 14.0f, juce::Justification::centred);

    // Subtle gothic quatrefoil filigree emblem in top-right near pilot lamp
    g.setColour(GothicSciFiLookAndFeel::brassDim().withAlpha(0.5f));
    const float fx = pilotCentre.x - 36.0f;
    const float fy = pilotCentre.y;
    g.drawEllipse(fx - 7.0f, fy - 7.0f, 14.0f, 14.0f, 0.9f);
    g.drawLine(fx - 11.0f, fy, fx + 11.0f, fy, 0.8f);
    g.drawLine(fx, fy - 11.0f, fx, fy + 11.0f, 0.8f);
}

void AetherPhaseAudioProcessorEditor::drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> crtArea)
{
    // Recessed gothic CRT housing
    juce::Path archClip;
    const float x0 = crtArea.getX();
    const float x1 = crtArea.getRight();
    const float cx = crtArea.getCentreX();
    const float yTop = crtArea.getY();
    const float archH = 34.0f;
    const float ySpring = yTop + archH;
    const float yBot = crtArea.getBottom();

    archClip.startNewSubPath(x0, yBot);
    archClip.lineTo(x0, ySpring);
    archClip.quadraticTo(x0, yTop + archH * 0.2f, cx, yTop);
    archClip.quadraticTo(x1, yTop + archH * 0.2f, x1, ySpring);
    archClip.lineTo(x1, yBot);
    archClip.closeSubPath();

    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(archClip);

        // Dark phosphor glass gradient
        juce::ColourGradient bg(juce::Colour(0xff0b1210), cx, crtArea.getCentreY(),
                                juce::Colour(0xff030505), x0, yBot, true);
        g.setGradientFill(bg);
        g.fillRect(crtArea);

        // Reticle graticule grid
        g.setColour(GothicSciFiLookAndFeel::phosphorJade().withAlpha(0.11f));
        const int cols = 8;
        const int rows = 6;
        for (int i = 1; i < cols; ++i)
        {
            const float gx = x0 + crtArea.getWidth() * (static_cast<float>(i) / static_cast<float>(cols));
            g.drawVerticalLine(static_cast<int>(gx), yTop, yBot);
        }
        for (int j = 1; j < rows; ++j)
        {
            const float gy = yTop + crtArea.getHeight() * (static_cast<float>(j) / static_cast<float>(rows));
            g.drawHorizontalLine(static_cast<int>(gy), x0, x1);
        }

        // Center zero-axis
        const float midY = crtArea.getCentreY() - 6.0f;
        g.setColour(GothicSciFiLookAndFeel::phosphorAmber().withAlpha(0.22f));
        g.drawHorizontalLine(static_cast<int>(midY), x0, x1);

        // Dual-trace waveforms (L = Amber, R = Jade)
        auto drawTrace = [&](const std::array<float, AetherPhaseAudioProcessor::scopeSize>& data,
                             juce::Colour col)
        {
            juce::Path wave;
            const float ampH = crtArea.getHeight() * 0.34f;
            for (int i = 0; i < AetherPhaseAudioProcessor::scopeSize; ++i)
            {
                const float px = x0 + (static_cast<float>(i) / static_cast<float>(AetherPhaseAudioProcessor::scopeSize - 1)) * crtArea.getWidth();
                const float py = midY - data[static_cast<size_t>(i)] * ampH;
                if (i == 0) wave.startNewSubPath(px, py);
                else        wave.lineTo(px, py);
            }
            // Soft CRT bloom pass
            g.setColour(col.withAlpha(0.22f));
            g.strokePath(wave, juce::PathStrokeType(4.5f));
            // Core phosphor beam
            g.setColour(col.withAlpha(0.95f));
            g.strokePath(wave, juce::PathStrokeType(1.5f));
        };

        drawTrace(scopeR, GothicSciFiLookAndFeel::phosphorJade());
        drawTrace(scopeL, GothicSciFiLookAndFeel::phosphorAmber());

        // Subtle CRT scanlines
        g.setColour(juce::Colours::black.withAlpha(0.18f));
        for (int sy = static_cast<int>(yTop); sy < static_cast<int>(yBot); sy += 3)
            g.drawHorizontalLine(sy, x0, x1);

        // Bottom Nixie-style telemetry readout strip
        const float delta = audioProcessor.apvts.getRawParameterValue(AetherPhaseAudioProcessor::paramDeltaHz)->load();
        const float a4    = audioProcessor.apvts.getRawParameterValue(AetherPhaseAudioProcessor::paramRefA4)->load();
        const int voices  = audioProcessor.getActiveVoiceCount();

        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillRect(x0, yBot - 24.0f, crtArea.getWidth(), 24.0f);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.setColour(GothicSciFiLookAndFeel::phosphorAmber());
        g.drawText("L: AMBER", x0 + 8.0f, yBot - 22.0f, 65.0f, 20.0f, juce::Justification::centredLeft);

        g.setColour(GothicSciFiLookAndFeel::phosphorJade());
        g.drawText("R: JADE", x1 - 73.0f, yBot - 22.0f, 65.0f, 20.0f, juce::Justification::centredRight);

        g.setColour(GothicSciFiLookAndFeel::ivoryLabel());
        const juce::String telemetry = "d=" + juce::String(delta, 1) + "Hz  |  A4=" + juce::String(a4, 1) + "  |  V:" + juce::String(voices);
        g.drawText(telemetry, x0 + 68.0f, yBot - 22.0f, crtArea.getWidth() - 136.0f, 20.0f, juce::Justification::centred);
    }

    // Outer gothic brass bezel around CRT
    drawGothicArch(g, crtArea, archH, GothicSciFiLookAndFeel::brassBright().withAlpha(0.85f), 2.0f);
    drawGothicArch(g, crtArea.expanded(3.0f), archH + 2.0f, GothicSciFiLookAndFeel::brassDim().withAlpha(0.55f), 1.0f);
}

void AetherPhaseAudioProcessorEditor::paint(juce::Graphics& g)
{
    drawRackChassis(g);
    drawOscilloscope(g, crtBounds);
    drawPilotLamp(g, pilotCentre, 9.0f);
}

void AetherPhaseAudioProcessorEditor::resized()
{
    const float earW = 38.0f;
    const float faceX = earW;
    const float faceW = static_cast<float>(getWidth()) - earW * 2.0f;

    pilotCentre = { faceX + faceW - 44.0f, 30.0f };

    // Left Bay: Delta & A4 knobs + Mode/Tuning switches
    const int leftX = static_cast<int>(faceX + 30.0f);
    deltaLabel.setBounds(leftX + 4, 102, 92, 16);
    deltaSlider.setBounds(leftX + 4, 118, 92, 94);

    refA4Label.setBounds(leftX + 100, 102, 92, 16);
    refA4Slider.setBounds(leftX + 100, 118, 92, 94);

    modeCenteredBtn.setBounds(leftX + 6,   226, 88, 24);
    modeBaseBtn.setBounds    (leftX + 102, 226, 88, 24);

    tune440Btn.setBounds(leftX + 6,   260, 88, 24);
    tune432Btn.setBounds(leftX + 102, 260, 88, 24);

    // Center Gothic CRT Oscilloscope
    crtBounds = { faceX + 248.0f, 68.0f, 256.0f, 258.0f };

    // Right Bay: ADSR + Aether Floor & Output
    const int rightX = static_cast<int>(faceX + faceW - 275.0f);
    const int kW = 60;
    const int kH = 74;

    attackLabel.setBounds (rightX + 4,   100, kW, 14);
    attackSlider.setBounds(rightX + 4,   114, kW, kH);

    decayLabel.setBounds  (rightX + 66,  100, kW, 14);
    decaySlider.setBounds (rightX + 66,  114, kW, kH);

    sustainLabel.setBounds (rightX + 128, 100, kW, 14);
    sustainSlider.setBounds(rightX + 128, 114, kW, kH);

    releaseLabel.setBounds (rightX + 190, 100, kW, 14);
    releaseSlider.setBounds(rightX + 190, 114, kW, kH);

    noiseLabel.setBounds  (rightX + 30,  204, 90, 16);
    noiseSlider.setBounds (rightX + 30,  220, 90, 90);

    masterLabel.setBounds (rightX + 135, 204, 90, 16);
    masterSlider.setBounds(rightX + 135, 220, 90, 90);

    // Bottom Rack Bezel: Instant Brainwave Δ Presets
    const int pY = 344;
    const int pH = 26;
    const int pW = 116;
    const int gap = 10;
    const int startPX = static_cast<int>(faceX + (faceW - (pW * 5 + gap * 4)) * 0.5f);

    presetDeltaBtn.setBounds(startPX + (pW + gap) * 0, pY, pW, pH);
    presetThetaBtn.setBounds(startPX + (pW + gap) * 1, pY, pW, pH);
    presetGaiaBtn.setBounds (startPX + (pW + gap) * 2, pY, pW, pH);
    presetAlphaBtn.setBounds(startPX + (pW + gap) * 3, pY, pW, pH);
    presetBetaBtn.setBounds (startPX + (pW + gap) * 4, pY, pW, pH);
}

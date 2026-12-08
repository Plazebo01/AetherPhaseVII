#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

class GothicSciFiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // Color palette: 1970s dark laboratory iron + aged brass + gothic crimson + CRT phosphor
    static juce::Colour ironDark()      { return juce::Colour(0xff0e0f12); }
    static juce::Colour ironPanel()     { return juce::Colour(0xff17181d); }
    static juce::Colour brassDim()      { return juce::Colour(0xff6b5531); }
    static juce::Colour brassBright()   { return juce::Colour(0xffc9a66b); }
    static juce::Colour phosphorAmber() { return juce::Colour(0xffffb347); }
    static juce::Colour phosphorJade()  { return juce::Colour(0xff4ee2b8); }
    static juce::Colour gothicCrimson() { return juce::Colour(0xff9e2a2b); }
    static juce::Colour ivoryLabel()    { return juce::Colour(0xffd9cfb8); }

    GothicSciFiLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, phosphorAmber());
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff090a0c));
        setColour(juce::Slider::textBoxOutlineColourId, brassDim().withAlpha(0.75f));
        setColour(juce::Label::textColourId, ivoryLabel());
    }

    // 1970s Fluted Bakelite Rotary Knob with Brass Cap & Radial Tick Marks
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height));
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.42f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Engraved radial tick marks
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const bool major = (i == 0 || i == numTicks - 1 || i == numTicks / 2);
            const float r0 = radius + 3.0f;
            const float r1 = radius + (major ? 8.0f : 5.5f);

            g.setColour(t <= sliderPosProportional ? phosphorAmber().withAlpha(0.85f)
                                                   : brassDim().withAlpha(0.65f));
            g.drawLine(cx + std::cos(a) * r0, cy + std::sin(a) * r0,
                       cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                       major ? 1.5f : 1.0f);
        }

        // Drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(cx - radius + 2.0f, cy - radius + 3.5f, radius * 2.0f, radius * 2.0f);

        // Outer metallic skirt
        juce::ColourGradient skirtGrad(juce::Colour(0xff2c2d33), cx - radius, cy - radius,
                                       juce::Colour(0xff09090b), cx + radius, cy + radius, false);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(brassDim().withAlpha(0.7f));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

        // Fluted bakelite body (10-flute scalloped star-circle)
        const float knobR = radius * 0.84f;
        juce::Path fluted;
        const int flutes = 10;
        const int steps = flutes * 6;
        for (int i = 0; i <= steps; ++i)
        {
            const float theta = angle + (static_cast<float>(i) / static_cast<float>(steps)) * juce::MathConstants<float>::twoPi;
            const float wave = std::cos(static_cast<float>(i) / static_cast<float>(steps) * juce::MathConstants<float>::twoPi * flutes);
            const float r = knobR * (0.94f + 0.06f * wave);
            const float px = cx + std::cos(theta) * r;
            const float py = cy + std::sin(theta) * r;
            if (i == 0) fluted.startNewSubPath(px, py);
            else        fluted.lineTo(px, py);
        }
        fluted.closeSubPath();

        juce::ColourGradient bodyGrad(juce::Colour(0xff2a292d), cx - knobR, cy - knobR,
                                      juce::Colour(0xff0b0b0d), cx + knobR, cy + knobR, false);
        g.setGradientFill(bodyGrad);
        g.fillPath(fluted);
        g.setColour(juce::Colour(0xff3d3b42).withAlpha(0.75f));
        g.strokePath(fluted, juce::PathStrokeType(0.9f));

        // Brushed antique brass center cap
        const float capR = radius * 0.44f;
        juce::ColourGradient brassGrad(brassBright(), cx - capR, cy - capR,
                                       brassDim().darker(0.45f), cx + capR, cy + capR, false);
        g.setGradientFill(brassGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Luminous pointer line
        const float pAngle = angle - juce::MathConstants<float>::halfPi;
        const float pStart = capR * 0.55f;
        const float pEnd   = knobR * 0.92f;
        g.setColour(phosphorAmber());
        g.drawLine(cx + std::cos(pAngle) * pStart, cy + std::sin(pAngle) * pStart,
                   cx + std::cos(pAngle) * pEnd,   cy + std::sin(pAngle) * pEnd, 2.2f);
    }

    // Engraved Brass / Iron Pushbutton
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour&, bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isToggled = button.getToggleState();

        juce::Colour fillTop = isToggled ? gothicCrimson().brighter(0.15f)
                                         : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff26272e) : juce::Colour(0xff18191e));
        juce::Colour fillBot = isToggled ? gothicCrimson().darker(0.55f) : juce::Colour(0xff0d0e11);

        if (shouldDrawButtonAsDown)
            fillTop = fillTop.darker(0.25f);

        juce::ColourGradient grad(fillTop, b.getTopLeft(), fillBot, b.getBottomLeft(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(b, 2.5f);

        g.setColour(isToggled ? phosphorAmber() : brassDim());
        g.drawRoundedRectangle(b, 2.5f, isToggled ? 1.3f : 1.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.setColour(button.getToggleState() ? phosphorAmber() : ivoryLabel().withAlpha(0.88f));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(3, 1),
                         juce::Justification::centred, 1);
    }

    juce::Font getLabelFont(juce::Label&) override
    {
        return juce::Font(juce::FontOptions(11.0f).withStyle("Bold"));
    }
};

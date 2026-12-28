#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace highflow::ui
{
inline const juce::Colour kBgPanelDark     { 0xff101014 };
inline const juce::Colour kBgSection       { 0xff16161d };
inline const juce::Colour kBorderSubtle    { 0xff292936 };
inline const juce::Colour kNeonPurple      { 0xff9d4edd };
inline const juce::Colour kNeonPurpleGlow  { 0xffc77dff };
inline const juce::Colour kTextPrimary     { 0xfff2f2f7 };
inline const juce::Colour kTextMuted       { 0xff9a9aad };
inline const juce::Colour kLedClipRed      { 0xffff2e4c };

class HighflowLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HighflowLookAndFeel()
    {
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff1a1a24));
        setColour(juce::ComboBox::textColourId, kTextPrimary);
        setColour(juce::ComboBox::outlineColourId, kBorderSubtle);
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff16161f));
        setColour(juce::PopupMenu::textColourId, kTextPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, kNeonPurple.withAlpha(0.35f));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(4.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Anillo exterior
        juce::Path track;
        track.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f,
                            rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff262633));
        g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Arco activo morado neon
        juce::Path activeArc;
        activeArc.addCentredArc(centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f,
                                rotaryStartAngle, angle, true);
        g.setColour(kNeonPurpleGlow);
        g.strokePath(activeArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Perilla metalica oscura
        const float knobR = radius * 0.72f;
        juce::ColourGradient grad(juce::Colour(0xff2d2d39), centre.x, centre.y - knobR,
                                  juce::Colour(0xff13131a), centre.x, centre.y + knobR, false);
        g.setGradientFill(grad);
        g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour(juce::Colour(0xff3c3c4c));
        g.drawEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.2f);

        // Indicador
        juce::Path pointer;
        const float pLen = knobR * 0.78f;
        pointer.addRoundedRectangle(-1.6f, -pLen, 3.2f, pLen * 0.55f, 1.5f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(kNeonPurpleGlow);
        g.fillPath(pointer);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour&, bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled = button.getToggleState();

        auto base = toggled ? kNeonPurple.withAlpha(0.28f) : juce::Colour(0xff1d1d27);
        if (shouldDrawButtonAsDown)
            base = base.brighter(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter(0.08f);

        g.setColour(base);
        g.fillRoundedRectangle(bounds, 5.0f);

        g.setColour(toggled ? kNeonPurpleGlow : kBorderSubtle);
        g.drawRoundedRectangle(bounds, 5.0f, toggled ? 1.5f : 1.0f);
    }
};

inline void drawCornerScrew(juce::Graphics& g, float cx, float cy)
{
    g.setColour(juce::Colour(0xff23232e));
    g.fillEllipse(cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
    g.setColour(juce::Colour(0xff3a3a48));
    g.drawEllipse(cx - 6.0f, cy - 6.0f, 12.0f, 12.0f, 1.0f);
    g.setColour(juce::Colour(0xff111117));
    g.drawLine(cx - 3.2f, cy - 3.2f, cx + 3.2f, cy + 3.2f, 1.4f);
}

inline void drawHighflowBrand(juce::Graphics& g, juce::Rectangle<float> area)
{
    // Logo HF inclinado + linea ondulada morada debajo + HIGHFLOW25
    auto logoArea = area.removeFromLeft(46.0f);
    g.setColour(kTextPrimary);
    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)).italicised());
    g.drawText("HF", logoArea.removeFromTop(22.0f), juce::Justification::centredLeft);

    juce::Path wave;
    const float wx = logoArea.getX() + 2.0f;
    const float wy = logoArea.getY() + 4.0f;
    wave.startNewSubPath(wx, wy);
    wave.cubicTo(wx + 8.0f, wy - 5.0f, wx + 16.0f, wy + 5.0f, wx + 26.0f, wy);
    g.setColour(kNeonPurpleGlow);
    g.strokePath(wave, juce::PathStrokeType(2.0f));

    auto textArea = area;
    g.setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
    g.setColour(kTextPrimary);
    g.drawText("HIGHFLOW", textArea.removeFromLeft(84.0f), juce::Justification::centredLeft);
    g.setColour(kNeonPurpleGlow);
    g.drawText("25", textArea, juce::Justification::centredLeft);
}
} // namespace highflow::ui
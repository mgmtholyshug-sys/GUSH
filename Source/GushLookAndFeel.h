#pragma once
#include <JuceHeader.h>

// shugbeats.com v2 skin: near-black panels, chrome knobs, neon accents, mono type.
namespace gushcolours
{
    inline const juce::Colour bg     { 0xff050505 };
    inline const juce::Colour panel  { 0xff0b0b0e };
    inline const juce::Colour panel2 { 0xff101016 };
    inline const juce::Colour line   { 0xff26262e };
    inline const juce::Colour ink    { 0xffe8e6df };
    inline const juce::Colour dim    { 0xff8b887d };
    inline const juce::Colour pink   { 0xffff2ea6 };
    inline const juce::Colour acid   { 0xff53fc18 };
    inline const juce::Colour cyan   { 0xff37e6ff };
    inline const juce::Colour amber  { 0xffffc61a };
}

class GushLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GushLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, gushcolours::cyan);
        setColour (juce::Slider::textBoxOutlineColourId, gushcolours::line);
        setColour (juce::ComboBox::backgroundColourId, juce::Colours::black);
        setColour (juce::ComboBox::textColourId, gushcolours::amber);
        setColour (juce::ComboBox::outlineColourId, gushcolours::line);
        setColour (juce::ComboBox::arrowColourId, gushcolours::cyan);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0e0e13));
        setColour (juce::PopupMenu::textColourId, gushcolours::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, gushcolours::pink);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        setColour (juce::ToggleButton::textColourId, gushcolours::ink);
        setColour (juce::ToggleButton::tickColourId, gushcolours::acid);
        setColour (juce::ToggleButton::tickDisabledColourId, gushcolours::dim);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff16161d));
        setColour (juce::TextButton::textColourOffId, gushcolours::ink);
        setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        setColour (juce::Label::textColourId, gushcolours::dim);
    }

    juce::Font getLabelFont (juce::Label&) override
    {
        return juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain);
    }

    juce::Font getPopupMenuFont() override
    {
        return juce::Font (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (1.5f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // value arc (cyan) under the knob
        {
            juce::Path arc;
            arc.addCentredArc (centre.x, centre.y, radius - 1.0f, radius - 1.0f, 0.0f,
                               rotaryStartAngle, angle, true);
            g.setColour (slider.isEnabled() ? gushcolours::cyan : gushcolours::dim);
            g.strokePath (arc, juce::PathStrokeType (2.0f));
        }
        // chrome body
        {
            juce::ColourGradient grad (juce::Colour (0xfff4f7fc), centre.x, bounds.getY(),
                                       juce::Colour (0xff202b3a), centre.x, bounds.getBottom(), false);
            grad.addColour (0.35, juce::Colour (0xffaebdd2));
            grad.addColour (0.52, juce::Colour (0xff5f7ea6));
            grad.addColour (0.75, juce::Colour (0xff8fb8d8));
            g.setGradientFill (grad);
            g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 2.0f, (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f);
        }
        // dark cap
        g.setColour (juce::Colour (0xff0c1119));
        const float capR = radius * 0.62f;
        g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        // pointer (pink)
        {
            juce::Point<float> p1 = centre.getPointOnCircumference (radius * 0.30f, angle);
            juce::Point<float> p2 = centre.getPointOnCircumference (radius * 0.88f, angle);
            g.setColour (slider.isEnabled() ? gushcolours::pink : gushcolours::dim);
            g.drawLine ({ p1, p2 }, 3.0f);
        }
    }

    void drawGroupComponentOutline (juce::Graphics& g, int width, int height, const juce::String& name,
                                    const juce::Justification&, juce::GroupComponent& gc) override
    {
        g.setColour (gushcolours::panel);
        g.fillRect (0, 0, width, height);
        g.setColour (gushcolours::panel2);
        g.fillRect (0, 0, width, 18);
        g.setColour (gushcolours::line);
        g.drawRect (0, 0, width, height, 1);
        g.drawLine (0.0f, 18.0f, (float) width, 18.0f, 1.0f);
        if (name.isNotEmpty())
        {
            g.setColour (gushcolours::pink);
            g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 12.5f, juce::Font::bold));
            g.drawText ("▓ " + name, 8, 2, width - 16, 15, juce::Justification::centredLeft);
        }
        juce::ignoreUnused (gc);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = button.getToggleState();
        g.setColour (juce::Colour (0xff101016));
        g.fillRect (bounds);
        g.setColour (on ? gushcolours::acid : gushcolours::line);
        g.drawRect (bounds, 1.0f);
        auto knob = bounds.withSizeKeepingCentre (14.0f, bounds.getHeight() - 6.0f);
        knob.setX (on ? bounds.getRight() - 17.0f : bounds.getX() + 3.0f);
        juce::ColourGradient grad (juce::Colour (0xffdfe6f2), knob.getX(), knob.getY(),
                                   juce::Colour (0xff7c8ca3), knob.getX(), knob.getBottom(), false);
        g.setGradientFill (grad);
        if (on) g.setColour (gushcolours::acid);
        g.fillRect (knob);
        juce::ignoreUnused (shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    }
};

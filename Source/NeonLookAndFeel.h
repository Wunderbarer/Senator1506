// Senator 1506 - CSSynth
// Cyberpunk-/Neon-Optik passend zu Diplomat, Admiral und Kapitaen:
// Regler und Slider leuchten heller, je hoeher der Wert ist.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace senator
{

namespace Neon
{
    const juce::Colour background { 0xff0a0a14 };
    const juce::Colour panel      { 0xff12121f };
    const juce::Colour panelEdge  { 0xff2a2a48 };
    const juce::Colour cyan       { 0xff00e5ff };
    const juce::Colour magenta    { 0xffff2fd6 };
    const juce::Colour violet     { 0xff8a5cff };
    const juce::Colour amber      { 0xffffb000 };
    const juce::Colour green      { 0xff3dff9a };
    const juce::Colour red        { 0xffff3355 };
    const juce::Colour text       { 0xffd8d8f0 };
    const juce::Colour dimText    { 0xff8080a8 };
}

class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Neon::background);
        setColour (juce::Label::textColourId, Neon::text);
        setColour (juce::Slider::textBoxTextColourId, Neon::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, Neon::panel.darker (0.4f));
        setColour (juce::ComboBox::outlineColourId, Neon::panelEdge);
        setColour (juce::ComboBox::textColourId, Neon::text);
        setColour (juce::ComboBox::arrowColourId, Neon::cyan);
        setColour (juce::PopupMenu::backgroundColourId, Neon::panel);
        setColour (juce::PopupMenu::textColourId, Neon::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Neon::magenta.withAlpha (0.35f));
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff05050c));
        setColour (juce::TextEditor::textColourId, Neon::cyan.brighter (0.3f));
        setColour (juce::TextEditor::outlineColourId, Neon::panelEdge);
        setColour (juce::TextEditor::focusedOutlineColourId, Neon::magenta);
        setColour (juce::TextEditor::highlightColourId, Neon::magenta.withAlpha (0.35f));
        setColour (juce::CaretComponent::caretColourId, Neon::magenta);
        setColour (juce::TextButton::textColourOffId, Neon::text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }

    static juce::Colour valueColour (float proportion, juce::Colour base)
    {
        // dunkler bei kleinen Werten, gleissend hell bei grossen
        return base.withMultipliedBrightness (0.45f + 0.55f * proportion)
                   .interpolatedWith (juce::Colours::white, 0.25f * proportion * proportion);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);
        const auto base = s.findColour (juce::Slider::rotarySliderFillColourId);
        const auto col = valueColour (pos, base);

        // Glow
        for (int i = 3; i >= 1; --i)
        {
            juce::Path glow;
            glow.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
            g.setColour (col.withAlpha (0.06f + 0.10f * pos));
            g.strokePath (glow, juce::PathStrokeType (3.0f + (float) i * 3.5f * (0.4f + pos), juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
        }

        // Spur
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
        g.setColour (Neon::panelEdge);
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
        g.setColour (col);
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Knopf
        const float kr = radius * 0.68f;
        juce::ColourGradient grad (juce::Colour (0xff2a2a40), centre.x, centre.y - kr,
                                   juce::Colour (0xff0c0c16), centre.x, centre.y + kr, false);
        g.setGradientFill (grad);
        g.fillEllipse (centre.x - kr, centre.y - kr, kr * 2, kr * 2);
        g.setColour (col.withAlpha (0.25f + 0.5f * pos));
        g.drawEllipse (centre.x - kr, centre.y - kr, kr * 2, kr * 2, 1.2f);

        // Zeiger
        juce::Path ptr;
        ptr.addRoundedRectangle (-1.5f, -kr + 3.0f, 3.0f, kr * 0.55f, 1.5f);
        g.setColour (col.brighter (0.2f));
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minPos, maxPos, style, s);
            return;
        }
        const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        const float prop = (float) s.valueToProportionOfLength (s.getValue());
        const auto track = r.withSizeKeepingCentre (r.getWidth(), 8.0f);
        g.setColour (Neon::panelEdge);
        g.fillRoundedRectangle (track, 4.0f);

        // Verlauf Cyan (Sprechen) -> Magenta (Singen), wird heller mit dem Wert
        juce::ColourGradient grad (Neon::cyan, track.getX(), 0, Neon::magenta, track.getRight(), 0, false);
        auto filled = track.withWidth (juce::jmax (0.0f, sliderPos - track.getX()));
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (valueColour (prop, Neon::magenta).withAlpha (0.07f + 0.08f * prop));
            g.fillRoundedRectangle (filled.expanded (0.0f, (float) i * 3.0f * (0.4f + prop)), 6.0f);
        }
        g.setGradientFill (grad);
        g.setOpacity (0.5f + 0.5f * prop);
        g.fillRoundedRectangle (filled, 4.0f);
        g.setOpacity (1.0f);

        const float th = 22.0f;
        auto thumb = juce::Rectangle<float> (sliderPos - 7.0f, r.getCentreY() - th * 0.5f, 14.0f, th);
        g.setColour (juce::Colour (0xff1c1c2c));
        g.fillRoundedRectangle (thumb, 3.0f);
        g.setColour (valueColour (prop, Neon::text));
        g.drawRoundedRectangle (thumb, 3.0f, 1.5f);
        g.fillRect (thumb.withSizeKeepingCentre (2.0f, th - 8.0f));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.5f);
        const bool on = b.getToggleState();
        const auto c = b.findColour (juce::TextButton::buttonOnColourId);
        if (on)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (c.withAlpha (0.08f));
                g.fillRoundedRectangle (r.expanded ((float) i * 1.5f), 6.0f);
            }
            g.setColour (c.withAlpha (0.35f));
            g.fillRoundedRectangle (r, 5.0f);
        }
        else
        {
            g.setColour (Neon::panel.darker (0.3f).brighter (highlighted ? 0.15f : 0.0f).darker (down ? 0.2f : 0.0f));
            g.fillRoundedRectangle (r, 5.0f);
        }
        g.setColour (on ? c : Neon::panelEdge.brighter (highlighted ? 0.4f : 0.0f));
        g.drawRoundedRectangle (r, 5.0f, on ? 1.6f : 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (15.0f, (float) h * 0.48f), juce::Font::bold));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down) override
    {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        auto led = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.28f);
        const auto c = b.findColour (juce::ToggleButton::tickColourId);
        if (on)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (led.expanded (4.0f));
        }
        g.setColour (on ? c : Neon::panelEdge.brighter (highlighted ? 0.3f : 0.0f).darker (down ? 0.2f : 0.0f));
        g.fillEllipse (led);
        g.setColour (on ? juce::Colours::white : Neon::dimText);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (4.0f), juce::Justification::centredLeft);
    }
};

} // namespace senator

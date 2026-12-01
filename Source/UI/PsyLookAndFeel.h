#pragma once
#include <JuceHeader.h>

// Psychedelic palette: brushed silver panels, black screens, space-blue glow
namespace psycol
{
    inline const juce::Colour bg         { 0xff05070d };   // deep space black
    inline const juce::Colour panel      { 0xff0c1220 };   // dark navy (inset screens)
    inline const juce::Colour panelDeep  { 0xff070a12 };   // LCD black
    inline const juce::Colour silverHi   { 0xffdfe3ea };   // brushed silver, top
    inline const juce::Colour silverLo   { 0xff9aa2af };   // brushed silver, bottom
    inline const juce::Colour silverEdge { 0xff5d6674 };   // bezels / outlines
    inline const juce::Colour ink        { 0xff0a0d14 };   // text on silver
    inline const juce::Colour inkDim     { 0xff2c3441 };   // small labels on silver
    inline const juce::Colour blue       { 0xff3d8bff };   // space blue (primary glow)
    inline const juce::Colour blueDark   { 0xff12388a };   // deep space blue
    inline const juce::Colour blueMid    { 0xff2563d6 };
    inline const juce::Colour text       { 0xffe3e8f0 };   // light text on black screens
    inline const juce::Colour dim        { 0xff7b8696 };   // dim text on black screens
    inline const juce::Colour accentCol  { 0xffd6e6ff };   // accent steps (ice white-blue)
    inline const juce::Colour slideCol   { 0xff22d6ff };   // slide steps (cyan)
}

class PsyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PsyLookAndFeel()
    {
        using namespace psycol;
        setColour (juce::ResizableWindow::backgroundColourId, bg);
        setColour (juce::Label::textColourId, ink);
        setColour (juce::Slider::textBoxTextColourId, ink);                 // value text under knobs (on silver)
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::backgroundColourId, panelDeep);
        setColour (juce::Slider::trackColourId, blueDark);
        setColour (juce::Slider::thumbColourId, blue);
        setColour (juce::ComboBox::backgroundColourId, panelDeep);
        setColour (juce::ComboBox::outlineColourId, silverEdge);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, blue);
        setColour (juce::PopupMenu::backgroundColourId, panelDeep);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, dim);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, blueDark);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextButton::buttonColourId, panelDeep);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ToggleButton::textColourId, ink);
        setColour (juce::TextEditor::backgroundColourId, panelDeep);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::highlightColourId, blueDark);
        setColour (juce::TextEditor::outlineColourId, silverEdge);
        setColour (juce::TextEditor::focusedOutlineColourId, blue);
        setColour (juce::CaretComponent::caretColourId, blue);
    }

    static juce::Font mono (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    juce::Font getLabelFont (juce::Label& l) override        { return mono (l.getFont().getHeight()); }
    juce::Font getComboBoxFont (juce::ComboBox&) override    { return mono (13.0f); }
    juce::Font getPopupMenuFont() override                   { return mono (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return mono (juce::jmin (13.0f, (float) h * 0.55f), true); }

    // ---- 3D knob: recessed well, soft shadow, bevelled silver collar, glossy black cap, glowing blue arc ----
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace psycol;
        // glow: brightens while you turn a knob (or while a preset / automation moves it), and while the mouse is over it
        const float glow = juce::jlimit (0.0f, 1.0f, (float) (double) slider.getProperties().getWithDefault ("glow", 0.0)
                                                     + (slider.isMouseOverOrDragging() ? 0.30f : 0.0f));
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        if (radius < 8.0f) return;
        const auto c = b.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float arcR = radius - 2.0f;

        // value track + glowing arc
        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff1b2230).withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.strokePath (track, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (blue.withAlpha (0.08f * (float) i * (1.0f + 2.2f * glow)));
            g.strokePath (val, juce::PathStrokeType (3.0f + (float) i * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (blue);
        g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // knob body
        const float body = radius * 0.70f;
        if (glow > 0.01f)                                                         // soft halo behind the cap
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (blue.withAlpha (0.10f * glow * (float) i));
                g.fillEllipse (c.x - body - 2.0f - (float) i * 2.5f, c.y - body - 2.0f - (float) i * 2.5f, (body + 2.0f + (float) i * 2.5f) * 2.0f, (body + 2.0f + (float) i * 2.5f) * 2.0f);
            }
        for (int i = 4; i >= 1; --i)                                              // soft drop shadow, offset down-right
        {
            g.setColour (juce::Colours::black.withAlpha (0.10f * (float) i));
            g.fillEllipse (c.x - body - 1.0f + (float) (5 - i) * 0.3f, c.y - body + 2.5f + (float) (5 - i) * 0.5f,
                           body * 2.0f + 2.0f, body * 2.0f + 2.0f);
        }
        const float collar = body + 2.5f;                                         // bevelled silver collar
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f5fa), c.x - collar * 0.5f, c.y - collar,
                                                 juce::Colour (0xff6c7584), c.x + collar * 0.5f, c.y + collar, false));
        g.fillEllipse (c.x - collar, c.y - collar, collar * 2.0f, collar * 2.0f);
        g.setColour (juce::Colour (0xff2c3340));
        g.drawEllipse (c.x - collar, c.y - collar, collar * 2.0f, collar * 2.0f, 1.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b566a), c.x - body * 0.45f, c.y - body * 0.75f,        // glossy cap
                                                 juce::Colour (0xff04070c), c.x + body * 0.55f, c.y + body * 0.95f, true));
        g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);

        juce::Path gloss;                                                         // specular highlight on the upper-left
        gloss.addCentredArc (c.x, c.y, body * 0.82f, body * 0.82f, 0.0f, -2.5f, -0.9f, true);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.strokePath (gloss, juce::PathStrokeType (body * 0.16f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.0f);

        juce::Path ptr;                                                           // pointer
        ptr.addRoundedRectangle (-1.8f, -body + 3.0f, 3.6f, body * 0.52f, 1.8f);
        ptr.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
        g.setColour (blue.withAlpha (0.35f));
        g.strokePath (ptr, juce::PathStrokeType (3.0f));
        g.setColour (juce::Colour (0xffeaf3ff));
        g.fillPath (ptr);
    }

    // ---- LED style toggle -----------------------------------------------------------
    // Horizontal bar sliders tagged "bipolar" (the modulation amounts) fill outwards from the centre.
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style != juce::Slider::LinearBar || ! (bool) s.getProperties().getWithDefault ("bipolar", false))
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
            return;
        }
        auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (0.5f);
        g.setColour (psycol::panelDeep);  g.fillRoundedRectangle (r, 4.0f);
        const float mid = r.getX() + r.getWidth() * (float) s.valueToProportionOfLength (0.0);
        const float a = std::min (mid, pos), b = std::max (mid, pos);
        auto fill = juce::Rectangle<float> (a, r.getY() + 1.0f, std::max (1.0f, b - a), r.getHeight() - 2.0f);
        g.setGradientFill (juce::ColourGradient (psycol::blue.withAlpha (0.85f), 0.0f, fill.getY(), psycol::blueDark, 0.0f, fill.getBottom(), false));
        g.fillRoundedRectangle (fill, 3.0f);
        g.setColour (psycol::dim);        g.drawVerticalLine ((int) mid, r.getY() + 2.0f, r.getBottom() - 2.0f);
        g.setColour (psycol::blueDark);   g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool) override
    {
        using namespace psycol;
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        const float d = juce::jmin (r.getHeight(), 16.0f);
        auto led = juce::Rectangle<float> (r.getX() + 2.0f, r.getCentreY() - d * 0.5f, d, d);
        const bool on = b.getToggleState();
        if (on)
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (blue.withAlpha (0.12f * (float) i));
                g.fillEllipse (led.expanded ((float) i * 2.0f));
            }
        g.setColour (on ? blue : panelDeep);
        g.fillEllipse (led);
        g.setColour (hover ? blue : silverEdge);
        g.drawEllipse (led, 1.4f);
        g.setColour (on ? ink : inkDim);
        g.setFont (mono (12.0f, true));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (d + 8.0f).toNearestInt(), juce::Justification::centredLeft);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override
    {
        using namespace psycol;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState() || down;
        auto top = on ? blueDark.darker (0.4f) : juce::Colour (0xff2b3445);
        auto bot = on ? blueDark                : juce::Colour (0xff0a0e16);
        if (hover && ! on) { top = top.brighter (0.15f); bot = bot.brighter (0.1f); }
        if (! on) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 4.0f); }   // drop shadow
        g.setGradientFill (juce::ColourGradient (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.05f : 0.18f));                                                           // top bevel highlight
        g.drawLine (r.getX() + 4.0f, r.getY() + 1.0f, r.getRight() - 4.0f, r.getY() + 1.0f, 1.0f);
        g.setColour (on || hover ? blue : silverEdge);
        g.drawRoundedRectangle (r, 4.0f, on ? 1.6f : 1.2f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace psycol;
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        g.setColour (panelDeep);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.hasKeyboardFocus (true) ? blue : silverEdge);
        g.drawRoundedRectangle (r, 4.0f, 1.2f);
        juce::Path arrow;
        const float cx = (float) w - 12.0f, cy = (float) h * 0.5f;
        arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour (blue);
        g.fillPath (arrow);
    }
};

#pragma once
#include <JuceHeader.h>
#include <complex>
#include "PsyLookAndFeel.h"
#include "PluginProcessor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// ---------------------------------------------------------------------------------------
// A titled panel that lays its children out in one row, weighted by width.
// ---------------------------------------------------------------------------------------
class Section : public juce::Component
{
public:
    explicit Section (juce::String t, bool layoutChildren = true) : title (std::move (t)), doLayout (layoutChildren) {}

    // new-style panel: title on the left with a round LED. With no callbacks the LED is a plain "active" light;
    // with callbacks it is a real on/off switch (click the LED).
    void setLedTitle (std::function<bool()> isOn = {}, std::function<void()> toggle = {})
    {
        ledTitle = true; ledState = std::move (isOn); ledToggle = std::move (toggle);
    }
    void setFlash (float f) { if (f != flash) { flash = f; repaint(); } }
    void setGlowOutline (bool on) { glowOutline = on; }
    void setTitle (const juce::String& t) { title = t; repaint(); }
    bool ledIsOn() const { return ledState ? ledState() : true; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (ledTitle && ledToggle && e.position.x < 150.0f && e.position.y < 28.0f) { ledToggle(); repaint(); }
    }

    void addChild (juce::Component& c, float weight = 1.0f)
    {
        addAndMakeVisible (c);
        items.push_back ({ &c, weight });
    }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        auto r = getLocalBounds().toFloat().reduced (0.5f);

        // one flat brushed-silver faceplate panel (neighbouring panels sit almost edge to edge, like a hardware front)
        g.setGradientFill (juce::ColourGradient (silverHi, 0.0f, r.getY(), silverLo, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.04f));                      // fine brushed streaks
        for (float y = r.getY() + 3.0f; y < r.getBottom() - 2.0f; y += 3.0f)
            g.drawHorizontalLine ((int) y, r.getX() + 4.0f, r.getRight() - 4.0f);
        // raised metal plate: bright bevel on the top and left, dark bevel on the bottom and right, soft inner shadow at the edges
        g.setColour (juce::Colours::white.withAlpha (0.80f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 1.0f, r.getRight() - 4.0f, r.getY() + 1.0f, 1.6f);
        g.drawLine (r.getX() + 1.0f, r.getY() + 4.0f, r.getX() + 1.0f, r.getBottom() - 4.0f, 1.2f);
        g.setColour (juce::Colour (0xff2a313d).withAlpha (0.70f));
        g.drawLine (r.getX() + 4.0f, r.getBottom() - 1.0f, r.getRight() - 4.0f, r.getBottom() - 1.0f, 1.8f);
        g.drawLine (r.getRight() - 1.0f, r.getY() + 4.0f, r.getRight() - 1.0f, r.getBottom() - 4.0f, 1.4f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.10f), 0.0f, r.getBottom() - 14.0f, juce::Colours::transparentBlack, 0.0f, r.getBottom() - 30.0f, false));
        g.fillRoundedRectangle (r.withTrimmedTop (r.getHeight() - 14.0f), 4.0f);
        g.setColour (silverEdge.withAlpha (0.8f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);

        if (glowOutline)
        {
            for (int i = 3; i >= 1; --i) { g.setColour (blue.withAlpha (0.10f * (float) (4 - i))); g.drawRoundedRectangle (r.expanded ((float) i * 0.8f), 5.0f, 1.6f); }
            g.setColour (blue.withAlpha (0.95f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.8f);
        }
        if (flash > 0.01f)
        {
            for (int i = 4; i >= 1; --i) { g.setColour (blue.withAlpha (flash * 0.18f * (float) (5 - i))); g.drawRoundedRectangle (r.expanded ((float) i * 0.9f), 5.0f, 2.0f); }
            g.setColour (blue.withAlpha (flash)); g.drawRoundedRectangle (r, 4.0f, 2.2f);
        }

        if (ledTitle)
        {
            const bool on = ledIsOn();
            const auto led = juce::Rectangle<float> (14.0f, 7.0f, 15.0f, 15.0f);
            if (on) for (int i = 3; i >= 1; --i) { g.setColour (blue.withAlpha (0.14f * (float) i)); g.fillEllipse (led.expanded ((float) i * 1.6f)); }
            g.setColour (juce::Colour (0xff0a1020)); g.fillEllipse (led);
            g.setColour (on ? blue : silverEdge); g.drawEllipse (led.reduced (0.8f), on ? 2.6f : 1.4f);
            if (on) { g.setColour (juce::Colour (0xffbfe0ff).withAlpha (0.8f)); g.fillEllipse (led.reduced (5.0f)); }
            g.setFont (PsyLookAndFeel::mono (16.0f, true));
            g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawText (title, 37, 6, getWidth() - 40, 18, juce::Justification::centredLeft);
            g.setColour (ink);                                    g.drawText (title, 37, 5, getWidth() - 40, 18, juce::Justification::centredLeft);
            return;
        }
        // centred caption, like the printed titles on a hardware panel
        g.setFont (PsyLookAndFeel::mono (11.5f, true));
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawText (title, 0, 6, getWidth(), 14, juce::Justification::centred);
        g.setColour (inkDim);
        g.drawText (title, 0, 5, getWidth(), 14, juce::Justification::centred);
    }

    void resized() override
    {
        if (! doLayout) return;
        auto area = getLocalBounds().withTrimmedTop (ledTitle ? 30 : 24).reduced (6, 4);
        float total = 0.0f;
        for (auto& i : items) total += i.weight;
        if (total <= 0.0f) return;
        const float unit = (float) area.getWidth() / total;
        float x = (float) area.getX();
        for (auto& i : items)
        {
            const int w = juce::roundToInt (unit * i.weight);
            i.comp->setBounds ((int) x, area.getY(), w, area.getHeight());
            x += unit * i.weight;
        }
    }

private:
    struct Item { juce::Component* comp; float weight; };
    juce::String title;
    bool doLayout;
    std::vector<Item> items;
    bool ledTitle = false, glowOutline = false;
    float flash = 0.0f;
    std::function<bool()> ledState;
    std::function<void()> ledToggle;
};

// ---------------------------------------------------------------------------------------
class Knob : public juce::Component, private juce::Timer
{
public:
    Knob (APVTS& apvts, const juce::String& paramID, const juce::String& name) : label (name, name)
    {
        slider.onValueChange = [this] { glowAmt = 1.0f; slider.getProperties().set ("glow", 1.0); slider.repaint(); startTimerHz (30); };
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 14);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        slider.setPopupDisplayEnabled (false, false, nullptr);
        addAndMakeVisible (slider);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setColour (juce::Label::textColourId, psycol::inkDim);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::SliderAttachment> (apvts, paramID, slider);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (15));
        slider.setBounds (r);
    }
    void setTip (const juce::String& t) { slider.setTooltip (t); label.setTooltip (t); }
private:
    void timerCallback() override                       // let the glow fade out after the knob stops moving
    {
        glowAmt *= 0.86f;
        if (glowAmt < 0.03f) { glowAmt = 0.0f; stopTimer(); }
        slider.getProperties().set ("glow", (double) glowAmt);
        slider.repaint();
    }
    juce::Slider slider;
    juce::Label label;
    float glowAmt = 0.0f;
    std::unique_ptr<APVTS::SliderAttachment> attach;
};


// ---------------------------------------------------------------------------------------
class ChoiceBox : public juce::Component
{
public:
    ChoiceBox (APVTS& apvts, const juce::String& paramID, const juce::String& name) : label (name, name)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramID)))
            box.addItemList (cp->choices, 1);
        addAndMakeVisible (box);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setColour (juce::Label::textColourId, psycol::inkDim);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::ComboBoxAttachment> (apvts, paramID, box);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (15));
        box.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 6, maxBoxW), 24));
    }
    void setTip (const juce::String& t) { box.setTooltip (t); label.setTooltip (t); }
    void setMaxBoxWidth (int w) { maxBoxW = w; resized(); }
private:
    int maxBoxW = 110;
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
};

class ToggleBox : public juce::Component
{
public:
    ToggleBox (APVTS& apvts, const juce::String& paramID, const juce::String& name)
    {
        btn.setButtonText (name);
        addAndMakeVisible (btn);
        attach = std::make_unique<APVTS::ButtonAttachment> (apvts, paramID, btn);
    }
    void resized() override { btn.setBounds (getLocalBounds().withSizeKeepingCentre (getWidth(), 24)); }
    void setTip (const juce::String& t) { btn.setTooltip (t); }
private:
    juce::ToggleButton btn;
    std::unique_ptr<APVTS::ButtonAttachment> attach;
};

// ---------------------------------------------------------------------------------------
// Button with a drawn icon (and optional text / drop-down arrow), in the plugin's glossy style
class IconButton : public juce::Button
{
public:
    enum class Icon { None, Sine, FilterIc, Env, Grid, Heart, Copy, Shuffle, Pencil, Dice, Folder, Keys, Up, Down, Prev, Next };
    IconButton (const juce::String& text, Icon ic, bool dropArrow = false) : juce::Button (text), icon (ic), arrow (dropArrow) {}

    void paintButton (juce::Graphics& g, bool hover, bool down) override
    {
        using namespace psycol;
        getLookAndFeel().drawButtonBackground (g, *this, juce::Colours::transparentBlack, hover, down);
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        const bool on = getToggleState();
        const auto col = (on || (down && ! isFlat)) ? juce::Colours::white : (isEnabled() ? psycol::text : psycol::dim);
        const auto t = getButtonText();
        const float isz = juce::jmin (r.getHeight() - 6.0f, 20.0f);
        if (arrow) r.removeFromRight (22.0f);
        juce::Rectangle<float> ir;
        if (icon != Icon::None)
        {
            const float w = t.isEmpty() ? r.getWidth() : isz;
            ir = t.isEmpty() ? r.withSizeKeepingCentre (isz, isz) : r.removeFromLeft (w + 6.0f).withTrimmedLeft (4.0f).withSizeKeepingCentre (isz, isz);
            drawIcon (g, ir, col);
        }
        if (t.isNotEmpty())
        {
            g.setColour (col);
            g.setFont (PsyLookAndFeel::mono (juce::jmin (14.0f, getHeight() * 0.46f), true));
            g.drawText (t, r.toNearestInt(), icon == Icon::None && ! arrow ? juce::Justification::centred : (arrow ? juce::Justification::centredLeft : juce::Justification::centred), true);
        }
        if (arrow)
        {
            juce::Path a;  const float cx = (float) getWidth() - 14.0f, cy = (float) getHeight() * 0.5f;
            a.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 3.5f);
            g.setColour (blue); g.fillPath (a);
        }
    }
    bool isFlat = false;
private:
    void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) const
    {
        g.setColour (c);
        const auto st = juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path p;
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        switch (icon)
        {
            case Icon::Sine:     p.startNewSubPath (x, y + h * 0.5f);
                                 for (int i = 1; i <= 24; ++i) p.lineTo (x + w * (float) i / 24.0f, y + h * 0.5f - std::sin ((float) i / 24.0f * 6.2831853f) * h * 0.36f);
                                 g.strokePath (p, st); break;
            case Icon::FilterIc: g.drawEllipse (r.reduced (1.5f), 1.8f);
                                 p.startNewSubPath (x + w * 0.28f, y + h * 0.58f); p.quadraticTo (x + w * 0.5f, y + h * 0.2f, x + w * 0.72f, y + h * 0.62f);
                                 g.strokePath (p, st); break;
            case Icon::Env:      p.startNewSubPath (x, y + h * 0.9f); p.lineTo (x + w * 0.3f, y + h * 0.1f); p.lineTo (x + w * 0.45f, y + h * 0.55f);
                                 p.lineTo (x + w * 0.75f, y + h * 0.55f); p.lineTo (x + w, y + h * 0.9f); g.strokePath (p, st); break;
            case Icon::Grid:     for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
                                     g.fillRoundedRectangle (x + w * (float) i / 3.0f + 0.6f, y + h * (float) j / 3.0f + 0.6f, w / 3.0f - 1.8f, h / 3.0f - 1.8f, 1.2f);
                                 break;
            case Icon::Heart:    p.startNewSubPath (x + w * 0.5f, y + h * 0.9f);
                                 p.cubicTo (x - w * 0.25f, y + h * 0.4f, x + w * 0.2f, y - h * 0.15f, x + w * 0.5f, y + h * 0.25f);
                                 p.cubicTo (x + w * 0.8f, y - h * 0.15f, x + w * 1.25f, y + h * 0.4f, x + w * 0.5f, y + h * 0.9f);
                                 if (getToggleState()) g.fillPath (p); else g.strokePath (p, st); break;
            case Icon::Copy:     g.drawRoundedRectangle (x + w * 0.1f, y + h * 0.28f, w * 0.6f, h * 0.62f, 2.0f, 1.8f);
                                 g.drawRoundedRectangle (x + w * 0.3f, y + h * 0.08f, w * 0.6f, h * 0.62f, 2.0f, 1.8f); break;
            case Icon::Shuffle:  p.startNewSubPath (x, y + h * 0.25f); p.lineTo (x + w * 0.35f, y + h * 0.25f); p.lineTo (x + w * 0.65f, y + h * 0.75f); p.lineTo (x + w * 0.88f, y + h * 0.75f);
                                 p.startNewSubPath (x, y + h * 0.75f); p.lineTo (x + w * 0.35f, y + h * 0.75f); p.lineTo (x + w * 0.65f, y + h * 0.25f); p.lineTo (x + w * 0.88f, y + h * 0.25f);
                                 g.strokePath (p, st);
                                 { juce::Path a; a.addTriangle (x + w, y + h * 0.25f, x + w * 0.85f, y + h * 0.1f, x + w * 0.85f, y + h * 0.4f); g.fillPath (a);
                                   juce::Path b; b.addTriangle (x + w, y + h * 0.75f, x + w * 0.85f, y + h * 0.6f, x + w * 0.85f, y + h * 0.9f); g.fillPath (b); }
                                 break;
            case Icon::Pencil:   p.startNewSubPath (x + w * 0.1f, y + h * 0.9f); p.lineTo (x + w * 0.18f, y + h * 0.62f); p.lineTo (x + w * 0.72f, y + h * 0.08f);
                                 p.lineTo (x + w * 0.92f, y + h * 0.28f); p.lineTo (x + w * 0.38f, y + h * 0.82f); p.closeSubPath(); g.fillPath (p); break;
            case Icon::Dice:     g.drawRoundedRectangle (r.reduced (1.5f), 3.0f, 1.8f);
                                 for (auto q : { juce::Point<float> (0.3f, 0.3f), { 0.7f, 0.3f }, { 0.5f, 0.5f }, { 0.3f, 0.7f }, { 0.7f, 0.7f } })
                                     g.fillEllipse (x + w * q.x - 1.7f, y + h * q.y - 1.7f, 3.4f, 3.4f);
                                 break;
            case Icon::Folder:   p.addRoundedRectangle (x, y + h * 0.28f, w, h * 0.62f, 2.0f); p.addRoundedRectangle (x, y + h * 0.14f, w * 0.45f, h * 0.2f, 1.5f);
                                 g.setColour (juce::Colour (0xffffb92e)); g.fillPath (p); break;
            case Icon::Keys:     g.drawRoundedRectangle (r.reduced (1.0f), 2.0f, 1.6f);
                                 for (int i = 1; i < 5; ++i) g.drawVerticalLine ((int) (x + w * (float) i / 5.0f), y + h * 0.3f, y + h - 1.5f);
                                 for (int i : { 1, 2, 4 }) g.fillRect (x + w * (float) i / 5.0f - 1.8f, y + 1.5f, 3.6f, h * 0.5f);
                                 break;
            case Icon::Up:       p.startNewSubPath (x + w * 0.15f, y + h * 0.7f); p.lineTo (x + w * 0.5f, y + h * 0.3f); p.lineTo (x + w * 0.85f, y + h * 0.7f); g.strokePath (p, st); break;
            case Icon::Down:     p.startNewSubPath (x + w * 0.15f, y + h * 0.3f); p.lineTo (x + w * 0.5f, y + h * 0.7f); p.lineTo (x + w * 0.85f, y + h * 0.3f); g.strokePath (p, st); break;
            case Icon::Prev:     p.startNewSubPath (x + w * 0.65f, y + h * 0.1f); p.lineTo (x + w * 0.3f, y + h * 0.5f); p.lineTo (x + w * 0.65f, y + h * 0.9f); g.strokePath (p, st); break;
            case Icon::Next:     p.startNewSubPath (x + w * 0.35f, y + h * 0.1f); p.lineTo (x + w * 0.7f, y + h * 0.5f); p.lineTo (x + w * 0.35f, y + h * 0.9f); g.strokePath (p, st); break;
            default: break;
        }
    }
    Icon icon; bool arrow;
};

// ---------------------------------------------------------------------------------------
// Panel with two tabs along its top edge (each tab has a round LED).  Used for REVERB | DELAY (pick which one you see)
// and EQ | LIMITER (switch each on or off).  The editor places the controls itself.
class TabbedPanel : public Section
{
public:
    struct Tab { juce::String name; std::function<bool()> isOn; std::function<void()> onClick; };
    TabbedPanel() : Section ("", false) {}
    void setTabs (Tab a, Tab b) { tabs[0] = std::move (a); tabs[1] = std::move (b); }
    juce::Rectangle<int> tabRect (int i) const
    {
        auto r = getLocalBounds().reduced (12, 0).withTrimmedTop (9).withHeight (30);
        const int w = (r.getWidth() - 12) / 2;
        return i == 0 ? r.removeFromLeft (w) : r.removeFromRight (w);
    }
    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        Section::paint (g);
        for (int i = 0; i < 2; ++i)
        {
            auto r = tabRect (i).toFloat();
            const bool on = tabs[i].isOn && tabs[i].isOn();
            g.setColour (juce::Colours::black.withAlpha (0.30f)); g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 5.0f);
            g.setGradientFill (on ? juce::ColourGradient (juce::Colour (0xff1d58c8), 0.0f, r.getY(), juce::Colour (0xff0a2a73), 0.0f, r.getBottom(), false)
                                  : juce::ColourGradient (juce::Colour (0xff2c3544), 0.0f, r.getY(), juce::Colour (0xff0b0f18), 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, 5.0f);
            g.setColour (juce::Colours::white.withAlpha (on ? 0.14f : 0.12f)); g.drawLine (r.getX() + 5.0f, r.getY() + 1.0f, r.getRight() - 5.0f, r.getY() + 1.0f, 1.0f);
            g.setColour (on ? blue : silverEdge); g.drawRoundedRectangle (r, 5.0f, on ? 1.6f : 1.0f);
            const auto led = juce::Rectangle<float> (r.getX() + 14.0f, r.getCentreY() - 7.0f, 14.0f, 14.0f);
            if (on) for (int k = 3; k >= 1; --k) { g.setColour (blue.withAlpha (0.14f * (float) k)); g.fillEllipse (led.expanded ((float) k * 1.5f)); }
            g.setColour (on ? juce::Colour (0xffeaf3ff) : juce::Colour (0xff12161f)); g.fillEllipse (led);
            g.setColour (on ? blue : silverEdge); g.drawEllipse (led, 1.6f);
            g.setColour (on ? juce::Colours::white : dim);
            g.setFont (PsyLookAndFeel::mono (15.0f, true));
            g.drawText (tabs[i].name, r.withTrimmedLeft (36.0f).toNearestInt(), juce::Justification::centredLeft);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < 2; ++i)
            if (tabRect (i).contains (e.getPosition()) && tabs[i].onClick) { tabs[i].onClick(); repaint(); }
    }
    juce::Rectangle<int> contentArea() const { return getLocalBounds().reduced (10, 0).withTrimmedTop (44).withTrimmedBottom (6); }
private:
    Tab tabs[2];
};

// ---------------------------------------------------------------------------------------
// WAVE strip: two big lit buttons (saw / square) stacked in the narrow OSC panel
class WaveStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    WaveStrip (APVTS& apvts, const juce::String& paramID)
        : attach (*apvts.getParameter (paramID), [this] (float v) { index = juce::jlimit (0, 1, juce::roundToInt (v)); repaint(); })
    {
        attach.sendInitialUpdate();
    }
    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        for (int i = 0; i < 2; ++i)
        {
            auto b = cell (i);
            const bool on = (i == index);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 4.0f);
            g.setGradientFill (on ? juce::ColourGradient (juce::Colour (0xff1c2a52), 0.0f, b.getY(), juce::Colour (0xff070b18), 0.0f, b.getBottom(), false)
                                  : juce::ColourGradient (silverHi, 0.0f, b.getY(), silverEdge, 0.0f, b.getBottom(), false));
            g.fillRoundedRectangle (b, 4.0f);
            g.setColour (on ? blue : silverEdge); g.drawRoundedRectangle (b, 4.0f, on ? 1.6f : 1.0f);
            if (on) { g.setColour (blue.withAlpha (0.25f)); g.drawRoundedRectangle (b.expanded (1.5f), 5.0f, 2.0f); }
            g.setColour (on ? juce::Colour (0xffbfe0ff) : inkDim);
            juce::Path p;
            auto a = b.reduced (b.getWidth() * 0.22f, b.getHeight() * 0.26f);
            if (i == 0) { p.startNewSubPath (a.getX(), a.getBottom()); p.lineTo (a.getRight(), a.getY()); p.lineTo (a.getRight(), a.getBottom()); }
            else        { p.startNewSubPath (a.getX(), a.getBottom()); p.lineTo (a.getX(), a.getY()); p.lineTo (a.getCentreX(), a.getY());
                          p.lineTo (a.getCentreX(), a.getBottom()); p.lineTo (a.getRight(), a.getBottom()); }
            g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < 2; ++i) if (cell (i).contains (e.position)) attach.setValueAsCompleteGesture ((float) i);
    }
    void setTip (const juce::String& t) { setTooltip (t); }
private:
    juce::Rectangle<float> cell (int i) const
    {
        auto b = getLocalBounds().toFloat().reduced (8.0f, 2.0f);
        const float h = (b.getHeight() - 8.0f) * 0.5f;
        return { b.getX(), b.getY() + (float) i * (h + 8.0f), b.getWidth(), h };
    }
    int index = 0;
    juce::ParameterAttachment attach;
};

// ---------------------------------------------------------------------------------------
// PLAY MODE dial: a three-position selector, EXT / SEQ / ARP.
//   EXT = keys and MIDI clips play notes (normal synth)   SEQ = hold a key to play the pattern at that pitch   ARP = arpeggiator
// Click a label (or the knob's left / middle / right) to choose, or scroll the mouse wheel.
// ---------------------------------------------------------------------------------------
class ModeDial : public juce::Component, public juce::SettableTooltipClient
{
public:
    ModeDial (APVTS& apvts, const juce::String& paramID, const juce::String& title)
        : caption (title),
          attach (*apvts.getParameter (paramID), [this] (float v) { index = juce::jlimit (0, 2, juce::roundToInt (v)); repaint(); })
    {
        attach.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        g.setFont (PsyLookAndFeel::mono (16.0f, true));
        const juce::Rectangle<int> capR (0, getHeight() - 24, getWidth(), 24);
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawText (caption, capR.translated (0, 1), juce::Justification::centred);
        g.setColour (ink); g.drawText (caption, capR, juce::Justification::centred);

        const auto d = dialArea();
        const float cx = d.getCentreX(), cy = d.getCentreY(), r = d.getWidth() * 0.5f;
        // big metal dial: soft shadow, bright bevelled ring, dark groove, light cap with a chunky white pointer bar
        for (int i = 8; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.065f));
            g.fillEllipse (d.expanded ((float) i * 0.9f).translated (0.0f, (float) i * 1.4f));
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffdfdff), cx - r * 0.6f, cy - r, juce::Colour (0xff59616f), cx + r * 0.6f, cy + r, false));
        g.fillEllipse (d);
        g.setColour (juce::Colour (0xff1b212b)); g.drawEllipse (d, 1.4f);
        auto groove = d.reduced (r * 0.10f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a202b), cx, cy - r, juce::Colour (0xff6d7788), cx, cy + r, false));
        g.fillEllipse (groove);
        auto cap = d.reduced (r * 0.15f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeef1f6), cx - r * 0.5f, cy - r * 0.7f, juce::Colour (0xff8c95a4), cx + r * 0.5f, cy + r * 0.8f, false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawEllipse (cap.reduced (1.0f), 1.2f);
        // pointer: a wide rounded bar from the centre to near the rim (rotates with the dial)
        const float a = angleOf (index);
        juce::Path bar;  bar.addRoundedRectangle (-r * 0.19f, -r * 0.80f, r * 0.38f, r * 1.18f, r * 0.12f);
        const auto xf = juce::AffineTransform::rotation (a).translated (cx, cy);
        juce::Path shadowBar (bar);  shadowBar.applyTransform (xf.translated (2.0f, 3.0f));
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillPath (shadowBar);
        bar.applyTransform (xf);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffffff), cx - r * 0.2f, cy - r * 0.6f, juce::Colour (0xffb7bfcc), cx + r * 0.2f, cy + r * 0.4f, false));
        g.fillPath (bar);
        g.setColour (juce::Colour (0xff424a58)); g.strokePath (bar, juce::PathStrokeType (1.0f));
        g.setColour (blue.withAlpha (0.9f));                                       // blue indicator line on the bar
        g.drawLine (cx + std::sin (a) * r * 0.42f, cy - std::cos (a) * r * 0.42f, cx + std::sin (a) * r * 0.74f, cy - std::cos (a) * r * 0.74f, 2.4f);

        // the three positions
        static const char* names[3] = { "EXT", "SEQ", "ARP" };
        g.setFont (PsyLookAndFeel::mono (15.0f, true));
        for (int i = 0; i < 3; ++i)
        {
            const float ang = angleOf (i), lr = r + 17.0f - (i == 1 ? 0.0f : 4.0f) * 0.0f;
            const juce::Point<float> p (cx + std::sin (ang) * lr, cy - std::cos (ang) * lr);
            const bool on = (i == index);
            g.setColour (on ? ink : inkDim.withAlpha (0.8f));
            g.drawText (names[i], juce::Rectangle<float> (40.0f, 14.0f).withCentre (p), juce::Justification::centred);
            g.setColour (on ? blue : silverEdge);
            g.fillEllipse (juce::Rectangle<float> (on ? 6.0f : 4.0f, on ? 6.0f : 4.0f).withCentre ({ cx + std::sin (ang) * (r + 3.0f), cy - std::cos (ang) * (r + 3.0f) }));
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const float cx = dialArea().getCentreX();
        const int pick = e.position.x < cx - 14.0f ? idxAt (0) : (e.position.x > cx + 14.0f ? idxAt (2) : idxAt (1));
        set (pick);
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (w.deltaY > 0.0f) set (idxAt (juce::jmin (2, posOf (index) + 1))); else if (w.deltaY < 0.0f) set (idxAt (juce::jmax (0, posOf (index) - 1)));
    }
    void setTip (const juce::String& t) { setTooltip (t); }

private:
    static int posOf (int i) { return i; }          // dial reads EXT - SEQ - ARP left to right
    static int idxAt (int pos) { return pos; }
    static float angleOf (int i) { return juce::degreesToRadians (-52.0f + 52.0f * (float) posOf (i)); }
    juce::Rectangle<float> dialArea() const
    {
        auto b = getLocalBounds().toFloat().withTrimmedBottom (26.0f).withTrimmedTop (34.0f);
        const float s = juce::jmin (b.getWidth() - 86.0f, b.getHeight() - 2.0f);
        return juce::Rectangle<float> (s, s).withCentre (b.getCentre());
    }
    void set (int i) { attach.setValueAsCompleteGesture ((float) juce::jlimit (0, 2, i)); }

    juce::String caption;
    int index = 0;
    juce::ParameterAttachment attach;
};

// Small labelled horizontal bar slider (sequencer toolbar)
class MiniSlider : public juce::Component
{
public:
    MiniSlider (APVTS& apvts, const juce::String& paramID, const juce::String& name) : label (name, name)
    {
        slider.setSliderStyle (juce::Slider::LinearBar);
        slider.setTextBoxIsEditable (false);
        slider.setColour (juce::Slider::textBoxTextColourId, psycol::text);   // light text on the dark bar
        addAndMakeVisible (slider);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setColour (juce::Label::textColourId, psycol::inkDim);
        addAndMakeVisible (label);
        attach = std::make_unique<APVTS::SliderAttachment> (apvts, paramID, slider);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        slider.setBounds (r.reduced (3, 1));
    }
    void setTip (const juce::String& t) { slider.setTooltip (t); label.setTooltip (t); }
private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> attach;
};

// ---------------------------------------------------------------------------------------
// "DRAG MIDI" pad: drag it out of the plugin window into a DAW track to drop the pattern
// as a MIDI clip.
// ---------------------------------------------------------------------------------------
// Combo box without a caption (used in the modulation matrix rows).
class MiniChoice : public juce::Component
{
public:
    MiniChoice (APVTS& apvts, const juce::String& paramID)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramID)))
            box.addItemList (cp->choices, 1);
        addAndMakeVisible (box);
        attach = std::make_unique<APVTS::ComboBoxAttachment> (apvts, paramID, box);
    }
    void resized() override { box.setBounds (getLocalBounds().reduced (1, 1)); }
private:
    juce::ComboBox box;
    std::unique_ptr<APVTS::ComboBoxAttachment> attach;
};

// One row of the modulation matrix:  [source]  ->  [destination]  [amount bar -100%..+100%]
class ModSlotRow : public juce::Component
{
public:
    ModSlotRow (APVTS& apvts, int index)
        : src (apvts, PID::modSrc[index]), dst (apvts, PID::modDst[index]), num (juce::String (index + 1), juce::String (index + 1))
    {
        addAndMakeVisible (src); addAndMakeVisible (dst);
        bar.setSliderStyle (juce::Slider::LinearBar);
        bar.setTextBoxIsEditable (false);
        bar.setDoubleClickReturnValue (true, 0.0);
        bar.getProperties().set ("bipolar", true);
        bar.setColour (juce::Slider::textBoxTextColourId, psycol::text);
        addAndMakeVisible (bar);
        num.setJustificationType (juce::Justification::centred);
        num.setFont (juce::Font (juce::FontOptions (11.0f)));
        num.setColour (juce::Label::textColourId, psycol::inkDim);
        addAndMakeVisible (num);
        arrow.setText (juce::String ("->"), juce::dontSendNotification);
        arrow.setJustificationType (juce::Justification::centred);
        arrow.setColour (juce::Label::textColourId, psycol::inkDim);
        addAndMakeVisible (arrow);
        attach = std::make_unique<APVTS::SliderAttachment> (apvts, PID::modAmt[index], bar);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        num.setBounds (r.removeFromLeft (20));
        const int comboW = juce::roundToInt ((float) r.getWidth() * 0.30f);
        src.setBounds (r.removeFromLeft (comboW));
        arrow.setBounds (r.removeFromLeft (20));
        dst.setBounds (r.removeFromLeft (comboW));
        bar.setBounds (r.reduced (3, 2));
    }
private:
    MiniChoice src, dst;
    juce::Slider bar;
    juce::Label num, arrow;
    std::unique_ptr<APVTS::SliderAttachment> attach;
};

class MidiDragPad : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MidiDragPad (PsychedelicProcessor& p) : proc (p)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        auto r = getLocalBounds().toFloat().reduced (1.5f);
        g.setColour (hover ? blueDark.withAlpha (0.7f) : panelDeep);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (hover ? blue : blueDark);
        g.drawRoundedRectangle (r, 4.0f, 1.4f);

        g.setColour (blue);                                            // grip dots
        for (int cx = 0; cx < 2; ++cx)
            for (int cy = 0; cy < 3; ++cy)
                g.fillEllipse (r.getX() + 8.0f + (float) cx * 5.0f, r.getCentreY() - 7.0f + (float) cy * 6.0f - 1.5f, 3.0f, 3.0f);

        g.setColour (text);
        g.setFont (PsyLookAndFeel::mono (12.0f, true));
        g.drawText ("DRAG MIDI", r.withTrimmedLeft (22.0f), juce::Justification::centred);
    }

    void mouseEnter (const juce::MouseEvent&) override { hover = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown  (const juce::MouseEvent&) override { dragStarted = false; }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragStarted || e.getDistanceFromDragStart() < 6) return;
        dragStarted = true;

        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Psychedelic");
        dir.createDirectory();

        // tidy up old drag files (older than a day)
        for (auto& old : dir.findChildFiles (juce::File::findFiles, false, "*.mid"))
            if (old.getLastModificationTime() < juce::Time::getCurrentTime() - juce::RelativeTime::days (1.0))
                old.deleteFile();

        auto file = dir.getChildFile ("Psychedelic Pattern " + juce::Time::getCurrentTime().formatted ("%H-%M-%S") + ".mid");
        if (proc.writePatternMidi (file))
            juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (file.getFullPathName()), false, this);
    }

private:
    PsychedelicProcessor& proc;
    bool hover = false, dragStarted = false;
};

// ---------------------------------------------------------------------------------------
// Blue-on-black output scope with glow
// ---------------------------------------------------------------------------------------
class ScopeDisplay : public juce::Component, private juce::Timer
{
public:
    explicit ScopeDisplay (PsychedelicProcessor& p) : proc (p) { startTimerHz (30); }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        auto r = getLocalBounds().toFloat();
        g.setColour (panelDeep);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (blueDark.withAlpha (0.35f));
        g.drawHorizontalLine ((int) r.getCentreY(), 4.0f, r.getRight() - 4.0f);

        constexpr int N = 512;
        const int w = proc.scopeWrite.load (std::memory_order_relaxed);
        juce::Path path;
        for (int i = 0; i < N; ++i)
        {
            const int idx = (w - N + i + 2 * PsychedelicProcessor::kScopeSize) % PsychedelicProcessor::kScopeSize;
            const float s = juce::jlimit (-1.0f, 1.0f, proc.scope[(size_t) idx].load (std::memory_order_relaxed) * 1.6f);
            const float px = r.getX() + 3.0f + (r.getWidth() - 6.0f) * (float) i / (float) (N - 1);
            const float py = r.getCentreY() - s * (r.getHeight() * 0.42f);
            if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
        }
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (blue.withAlpha (0.08f * (float) k));
            g.strokePath (path, juce::PathStrokeType (1.2f + (float) k * 1.8f));
        }
        g.setColour (blue);
        g.strokePath (path, juce::PathStrokeType (1.3f));
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.8f);
        g.setColour (silverEdge);
        g.drawRoundedRectangle (r.expanded (1.0f), 6.0f, 1.0f);
    }
private:
    void timerCallback() override { repaint(); }
    PsychedelicProcessor& proc;
};

// ---------------------------------------------------------------------------------------
// Frequency response of the 3-pole resonant filter (H = 1 / ((1+jx)^3 + k))
// ---------------------------------------------------------------------------------------
class FilterDisplay : public juce::Component, private juce::Timer
{
public:
    explicit FilterDisplay (APVTS& a) : apvts (a) { startTimerHz (30); }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        auto r = getLocalBounds().toFloat().reduced (3.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff03050a), 0.0f, r.getY(), panelDeep, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);

        const float fc  = apvts.getRawParameterValue (PID::cutoff)->load();
        const float res = apvts.getRawParameterValue (PID::res)->load();
        const float rr  = res * psy::LadderFilter::kMaxRes;                       // feedback gain, same maths as the filter
        const float makeup = (1.0f + 0.18f * rr) / (1.0f + 0.9f * res * res * res);
        const float tap = psy::LadderFilter::kTapMix;

        auto xOfFreq = [&] (float f) { return r.getX() + r.getWidth() * std::log (f / 10.0f) / std::log (2000.0f); };
        g.setColour (blueDark.withAlpha (0.45f));
        for (float f : { 100.0f, 1000.0f, 10000.0f }) g.drawVerticalLine ((int) xOfFreq (f), r.getY(), r.getBottom());

        juce::Path p;
        const int pts = 180;
        for (int i = 0; i < pts; ++i)
        {
            const float f = 10.0f * std::pow (2000.0f, (float) i / (float) (pts - 1));
            const std::complex<float> sp (1.0f, f / fc);                          // (1 + jx)
            const std::complex<float> den = sp * sp * sp * sp + rr;
            const std::complex<float> num = tap * sp + (1.0f - tap);              // blend of the 3rd / 4th stage taps
            const float mag = std::abs (num / den) * makeup;
            const float db = juce::jlimit (-36.0f, 30.0f, 20.0f * std::log10 (std::max (mag, 1.0e-4f)));
            const float py = r.getBottom() - r.getHeight() * (db + 36.0f) / 66.0f;
            const float px = r.getX() + r.getWidth() * (float) i / (float) (pts - 1);
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        for (int j = 3; j >= 1; --j)
        {
            g.setColour (blue.withAlpha (0.08f * (float) j));
            g.strokePath (p, juce::PathStrokeType (1.5f + (float) j * 1.8f));
        }
        g.setColour (blue);
        g.strokePath (p, juce::PathStrokeType (1.6f));

        g.setColour (accentCol.withAlpha (0.7f));
        g.drawVerticalLine ((int) xOfFreq (fc), r.getY(), r.getBottom());          // cutoff marker

        g.setColour (juce::Colours::black.withAlpha (0.5f));                       // inset bezel
        g.drawRoundedRectangle (r, 5.0f, 1.6f);
        g.setColour (silverEdge);
        g.drawRoundedRectangle (r.expanded (1.0f), 6.0f, 1.0f);
    }
private:
    void timerCallback() override { repaint(); }
    APVTS& apvts;
};

// ---------------------------------------------------------------------------------------
// 16-step pattern editor with a STEP view and a PIANO ROLL view
// ---------------------------------------------------------------------------------------
class PatternEditor : public juce::Component, private juce::Timer
{
public:
    enum class View { Step, Piano };

    explicit PatternEditor (PsychedelicProcessor& p) : proc (p) { startTimerHz (30); }
    void setView (View v) { view = v; repaint(); }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        computeGeometry();
        const int len = juce::jlimit (1, 16, (int) proc.apvts.getRawParameterValue (PID::seqLen)->load());
        const int playing = proc.currentStep.load (std::memory_order_relaxed);
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

        g.setColour (panelDeep);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 5.0f);

        // column backgrounds + playhead
        for (int i = 0; i < 16; ++i)
        {
            auto col = juce::Rectangle<float> (gridX + (float) i * colW, area.getY(), colW, area.getHeight());
            if (i >= len) { g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRect (col); }
            else if (i == playing)
            {
                g.setColour (blue.withAlpha (0.22f)); g.fillRect (col);
                g.setColour (blue); g.fillRect (col.withHeight (3.0f));
                g.setColour (blue.withAlpha (0.5f)); g.fillRect (col.withTop (col.getBottom() - 3.0f));
            }
            if (i % 4 == 0) { g.setColour (blueDark.withAlpha (0.5f)); g.drawVerticalLine ((int) col.getX(), area.getY(), area.getBottom()); }
        }

        auto isBlack = [] (int semi) { return semi == 1 || semi == 3 || semi == 6 || semi == 8 || semi == 10; };
        g.setFont (PsyLookAndFeel::mono (10.0f, true));

        if (view == View::Step)
        {
            for (int r = 0; r < 12; ++r)
            {
                const int semi = 11 - r;
                const float y = area.getY() + (float) r * noteH;
                g.setColour (isBlack (semi) ? juce::Colours::black.withAlpha (0.35f) : blueDark.withAlpha (0.10f));
                g.fillRect (gridX, y, colW * 16.0f, noteH);
                g.setColour (blueDark.withAlpha (0.35f));
                g.drawHorizontalLine ((int) y, gridX, gridX + colW * 16.0f);
                g.setColour (isBlack (semi) ? dim : text);
                g.drawText (names[semi], (int) area.getX() + 2, (int) y, (int) labelW - 6, (int) noteH, juce::Justification::centredRight);
            }
            for (int i = 0; i < 16; ++i)
            {
                const auto s = proc.pattern.get (i);
                const float x = gridX + (float) i * colW;
                const float y = area.getY() + (float) (11 - s.semitone) * noteH;
                auto cell = juce::Rectangle<float> (x + 2.0f, y + 1.0f, colW - 4.0f, noteH - 2.0f);
                if (s.gate) drawNote (g, cell, s.accent);
                else { g.setColour (dim.withAlpha (0.5f)); g.drawRoundedRectangle (cell, 3.0f, 1.0f); }
            }
        }
        else
        {
            for (int r = 0; r < 36; ++r)
            {
                const int pitch = 35 - r, semi = pitch % 12;
                const float y = area.getY() + (float) r * noteH;
                g.setColour (isBlack (semi) ? juce::Colours::black.withAlpha (0.4f) : blueDark.withAlpha (0.10f));
                g.fillRect (gridX, y, colW * 16.0f, noteH);
                if (semi == 0)
                {
                    g.setColour (blueDark.withAlpha (0.7f));
                    g.drawHorizontalLine ((int) (y + noteH), gridX, gridX + colW * 16.0f);
                    g.setColour (text);
                    g.drawText ("C" + juce::String (pitch / 12 + 1), (int) area.getX() + 2, (int) y, (int) labelW - 6, (int) noteH, juce::Justification::centredRight);
                }
            }
            for (int i = 0; i < 16; ++i)
            {
                const auto s = proc.pattern.get (i);
                if (! s.gate) continue;
                const int pitch = (s.octave + 1) * 12 + s.semitone;
                const float x = gridX + (float) i * colW;
                const float y = area.getY() + (float) (35 - pitch) * noteH;
                auto cell = juce::Rectangle<float> (x + 1.0f, y + 0.5f, colW - 2.0f, juce::jmax (4.0f, noteH - 1.0f));
                drawNote (g, cell, s.accent);
                if (s.slide) { g.setColour (slideCol); g.fillRect (cell.getRight() - 2.0f, cell.getY(), 4.0f, cell.getHeight()); }
            }
        }

        // flag rows
        struct RowInfo { const char* name; juce::Colour col; };
        const RowInfo rows[] = { { "OCT", blue }, { "GATE", blue }, { "ACC", accentCol }, { "SLIDE", slideCol } };
        for (int fr = firstFlagRow(); fr < 4; ++fr)
        {
            const float y = flagTop + (float) (fr - firstFlagRow()) * rowH;
            g.setColour (dim);
            g.setFont (PsyLookAndFeel::mono (10.0f, true));
            g.drawText (rows[fr].name, (int) area.getX() + 2, (int) y, (int) labelW - 6, (int) rowH, juce::Justification::centredRight);
            for (int i = 0; i < 16; ++i)
            {
                const auto s = proc.pattern.get (i);
                auto cell = juce::Rectangle<float> (gridX + (float) i * colW + 2.0f, y + 2.0f, colW - 4.0f, rowH - 4.0f);
                bool on = false;
                if (fr == 1) on = s.gate; else if (fr == 2) on = s.accent; else if (fr == 3) on = s.slide;

                if (fr == 0)   // octave: down / up halves
                {
                    auto half = cell.withWidth (cell.getWidth() * 0.5f - 1.0f);
                    auto left = half, right = half.translated (half.getWidth() + 2.0f, 0.0f);
                    g.setColour (s.octave < 0 ? blue : panelDeep); g.fillRoundedRectangle (left, 2.0f);
                    g.setColour (s.octave > 0 ? blue : panelDeep); g.fillRoundedRectangle (right, 2.0f);
                    g.setColour (blueDark); g.drawRoundedRectangle (left, 2.0f, 1.0f); g.drawRoundedRectangle (right, 2.0f, 1.0f);
                    g.setColour (s.octave < 0 ? juce::Colours::black : dim); g.drawText ("-", left.toNearestInt(), juce::Justification::centred);
                    g.setColour (s.octave > 0 ? juce::Colours::black : dim); g.drawText ("+", right.toNearestInt(), juce::Justification::centred);
                    continue;
                }
                if (on)
                {
                    for (int k = 2; k >= 1; --k) { g.setColour (rows[fr].col.withAlpha (0.10f * (float) k)); g.fillRoundedRectangle (cell.expanded ((float) k), 3.0f); }
                    g.setColour (rows[fr].col);
                    g.fillRoundedRectangle (cell, 3.0f);
                }
                else { g.setColour (panel); g.fillRoundedRectangle (cell, 3.0f); }
                g.setColour (blueDark); g.drawRoundedRectangle (cell, 3.0f, 1.0f);
            }
        }
        g.setColour (blueDark);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 5.0f, 1.1f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        active = Active::None;
        before = proc.pattern.toString();            // so UNDO can take back a click / drag edit
        proc.pushUndo();
        handle (e.position, true);
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (proc.pattern.toString() == before) proc.dropLastUndo();      // nothing changed: do not clutter the undo list
    }
    void mouseDrag (const juce::MouseEvent& e) override { handle (e.position, false); }

private:
    enum class Active { None, Notes, Flag };

    void timerCallback() override { repaint(); }
    int firstFlagRow() const { return view == View::Step ? 0 : 1; }   // piano view has no OCT row

    void computeGeometry()
    {
        area = getLocalBounds().toFloat().reduced (3.0f);
        labelW = 44.0f;
        gridX  = area.getX() + labelW;
        colW   = (area.getWidth() - labelW) / 16.0f;
        const int flagRows = view == View::Step ? 4 : 3;
        rowH   = juce::jlimit (14.0f, 24.0f, area.getHeight() * 0.075f);
        const float gridH = area.getHeight() - rowH * (float) flagRows - 5.0f;
        noteH  = gridH / (view == View::Step ? 12.0f : 36.0f);
        flagTop = area.getY() + gridH + 5.0f;
    }

    static void drawNote (juce::Graphics& g, juce::Rectangle<float> cell, bool accent)
    {
        using namespace psycol;
        const auto c = accent ? accentCol : blue;
        for (int k = 2; k >= 1; --k) { g.setColour (c.withAlpha (0.10f * (float) k)); g.fillRoundedRectangle (cell.expanded ((float) k), 3.0f); }
        g.setColour (c);
        g.fillRoundedRectangle (cell, 3.0f);
    }

    void handle (juce::Point<float> p, bool first)
    {
        computeGeometry();
        if (p.x < gridX || p.x >= gridX + colW * 16.0f) return;
        const int col = juce::jlimit (0, 15, (int) ((p.x - gridX) / colW));
        auto s = proc.pattern.get (col);

        const bool inNotes = p.y >= area.getY() && p.y < flagTop - 5.0f;
        if (first)
        {
            if (inNotes) active = Active::Notes;
            else if (p.y >= flagTop)
            {
                active = Active::Flag;
                flagRow = firstFlagRow() + juce::jlimit (0, (view == View::Step ? 4 : 3) - 1, (int) ((p.y - flagTop) / rowH));
            }
        }

        if (active == Active::Notes)
        {
            const float rel = juce::jlimit (0.0f, 0.9999f, (p.y - area.getY()) / (noteH * (view == View::Step ? 12.0f : 36.0f)));
            int semi, oct;
            if (view == View::Step) { semi = 11 - (int) (rel * 12.0f); oct = s.octave; }
            else { const int pitch = 35 - (int) (rel * 36.0f); semi = pitch % 12; oct = pitch / 12 - 1; }

            if (first)
            {
                const bool same = s.gate && s.semitone == semi && s.octave == oct;
                paintValue = ! same;                                    // clicking a lit note erases it
            }
            if (paintValue) { s.semitone = semi; s.octave = oct; s.gate = true; }
            else            { s.gate = false; }
            proc.pattern.set (col, s);
        }
        else if (active == Active::Flag)
        {
            if (flagRow == 0)                                           // octave: down / up halves
            {
                if (! first) return;
                const bool up = (p.x - (gridX + (float) col * colW)) > colW * 0.5f;
                const int target = up ? 1 : -1;
                s.octave = (s.octave == target) ? 0 : target;
            }
            else
            {
                bool* flag = flagRow == 1 ? &s.gate : (flagRow == 2 ? &s.accent : &s.slide);
                if (first) paintValue = ! *flag;
                *flag = paintValue;
            }
            proc.pattern.set (col, s);
        }
    }

    PsychedelicProcessor& proc;
    View view = View::Step;
    Active active = Active::None;
    std::string before;
    int flagRow = 1;
    bool paintValue = true;
    juce::Rectangle<float> area;
    float labelW = 44.0f, gridX = 0.0f, colW = 10.0f, noteH = 10.0f, rowH = 18.0f, flagTop = 0.0f;
};

// ---------------------------------------------------------------------------------------
// Logo: a psychedelic mushroom (original artwork, drawn with paths): swirling rings, glowing blue cap with
// silver spots, silver stem. The glow pulses with the audio level.
// ---------------------------------------------------------------------------------------
class MushroomLogo : public juce::Component
{
public:
    void setPulse (float p) { if (std::fabs (p - pulse) > 0.01f) { pulse = p; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        const float s = (float) juce::jmin (getWidth(), getHeight());
        auto area = juce::Rectangle<float> (s, s).withCentre (getLocalBounds().toFloat().getCentre());
        const float x0 = area.getX(), y0 = area.getY(), cx = area.getCentreX();
        auto P = [&] (float fx, float fy) { return juce::Point<float> (x0 + fx * s, y0 + fy * s); };

        // aura
        g.setGradientFill (juce::ColourGradient (blue.withAlpha (0.30f + 0.35f * pulse), cx, y0 + s * 0.42f,
                                                 juce::Colours::transparentBlack, cx, y0 + s * 0.98f, true));
        g.fillEllipse (area.expanded (s * 0.06f));

        // swirl rings behind the mushroom
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (blue.withAlpha (0.22f - 0.05f * (float) i));
            juce::Path ring;
            ring.addCentredArc (cx, y0 + s * 0.46f, s * (0.34f + 0.07f * (float) i), s * (0.30f + 0.07f * (float) i),
                                0.0f, 0.6f + (float) i, 5.4f + (float) i * 0.5f, true);
            g.strokePath (ring, juce::PathStrokeType (1.2f));
        }

        // stem
        juce::Path stem;
        stem.startNewSubPath (P (0.40f, 0.55f));
        stem.cubicTo (P (0.44f, 0.70f), P (0.37f, 0.84f), P (0.35f, 0.94f));
        stem.quadraticTo (P (0.50f, 1.00f), P (0.65f, 0.94f));
        stem.cubicTo (P (0.63f, 0.84f), P (0.56f, 0.70f), P (0.60f, 0.55f));
        stem.closeSubPath();
        g.setGradientFill (juce::ColourGradient (silverHi, P (0.36f, 0.7f), juce::Colour (0xff6d7787), P (0.66f, 0.8f), false));
        g.fillPath (stem);
        g.setColour (silverEdge);
        g.strokePath (stem, juce::PathStrokeType (1.0f));

        // cap
        juce::Path cap;
        cap.startNewSubPath (P (0.08f, 0.60f));
        cap.cubicTo (P (0.06f, 0.20f), P (0.94f, 0.20f), P (0.92f, 0.60f));
        cap.quadraticTo (P (0.50f, 0.72f), P (0.08f, 0.60f));
        cap.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9cc8ff), P (0.35f, 0.25f), juce::Colour (0xff0d2f7a), P (0.65f, 0.70f), false));
        g.fillPath (cap);

        // gills hint under the cap
        g.setColour (juce::Colour (0xff0a1c4a).withAlpha (0.55f));
        for (int i = 0; i < 7; ++i)
        {
            const float fx = 0.20f + 0.10f * (float) i;
            g.drawLine (P (fx, 0.635f).x, P (fx, 0.635f).y, P (0.5f + (fx - 0.5f) * 0.25f, 0.585f).x, P (0.5f + (fx - 0.5f) * 0.25f, 0.585f).y, 0.8f);
        }

        // spots
        struct Spot { float x, y, r; };
        const Spot spots[] = { { 0.30f, 0.42f, 0.075f }, { 0.52f, 0.31f, 0.060f }, { 0.70f, 0.44f, 0.085f }, { 0.44f, 0.50f, 0.045f }, { 0.80f, 0.55f, 0.040f }, { 0.20f, 0.55f, 0.038f } };
        for (auto& sp : spots)
        {
            const auto c = P (sp.x, sp.y); const float rr = sp.r * s;
            g.setColour (blue.withAlpha (0.25f)); g.fillEllipse (c.x - rr * 1.5f, c.y - rr * 1.5f, rr * 3.0f, rr * 3.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x - rr * 0.4f, c.y - rr * 0.4f, silverLo, c.x + rr, c.y + rr, true));
            g.fillEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f);
        }

        // cap highlight + outline
        juce::Path shine; shine.startNewSubPath (P (0.18f, 0.40f)); shine.quadraticTo (P (0.26f, 0.26f), P (0.44f, 0.24f));
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (shine, juce::PathStrokeType (s * 0.03f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (silverHi.withAlpha (0.9f));
        g.strokePath (cap, juce::PathStrokeType (1.2f));

        // floating spores
        g.setColour (blue.withAlpha (0.8f));
        const juce::Point<float> sp[] = { P (0.14f, 0.18f), P (0.86f, 0.22f), P (0.92f, 0.78f), P (0.08f, 0.80f) };
        for (int i = 0; i < 4; ++i) g.fillEllipse (sp[i].x - 1.6f, sp[i].y - 1.6f, 3.2f, 3.2f);
    }
private:
    float pulse = 0.0f;
};

// small "MIDI IN" light that blinks when notes arrive from the host or a keyboard
class MidiLed : public juce::Component
{
public:
    void setLevel (float v) { if (std::fabs (v - level) > 0.01f) { level = v; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        auto r = getLocalBounds().toFloat();
        const float d = juce::jmin (12.0f, r.getHeight() - 4.0f);
        auto led = juce::Rectangle<float> (r.getX() + 2.0f, r.getCentreY() - d * 0.5f, d, d);
        if (level > 0.05f) { g.setColour (blue.withAlpha (0.25f * level)); g.fillEllipse (led.expanded (4.0f)); }
        g.setColour (juce::Colour (0xff0a0e16).interpolatedWith (blue, level));
        g.fillEllipse (led);
        g.setColour (silverEdge); g.drawEllipse (led, 1.2f);
        g.setColour (psycol::dim);
        g.setFont (PsyLookAndFeel::mono (10.5f, true));
        g.drawText ("MIDI IN", r.withTrimmedLeft (d + 8.0f).toNearestInt(), juce::Justification::centredLeft);
    }
private:
    float level = 0.0f;
};

// ---------------------------------------------------------------------------------------
// "MORE SOUND SETTINGS": the controls that are not on the main window (waveform, arpeggiator, LFO, chorus, output).
// Opened from SETTINGS. They are still part of every preset, so nothing is lost.
class ExtraPanel : public juce::Component
{
public:
    explicit ExtraPanel (APVTS& a)
        : wave (a, PID::wave, "WAVE"), arpMode (a, PID::arpMode, "MODE"), arpRate (a, PID::arpRate, "RATE"), arpOct (a, PID::arpOct, "OCTAVES"),
          arpGate (a, PID::arpGate, "GATE"), arpAccent (a, PID::arpAccent, "ACCENT"), arpSlide (a, PID::arpSlide, "SLIDE"), arpLatch (a, PID::arpLatch, "LATCH"),
          lfoShape (a, PID::lfoShape, "SHAPE"), lfoSync (a, PID::lfo1Sync, "SYNC"), lfoRate (a, PID::lfoRate, "RATE"), lfoTarget (a, PID::lfoTarget, "TARGET"), lfoDepth (a, PID::lfoDepth, "DEPTH"),
          chRate (a, PID::chRate, "RATE"), chDepth (a, PID::chDepth, "DEPTH"), chMix (a, PID::chMix, "MIX"),
          level (a, PID::level, "LEVEL"), ceil (a, PID::limCeil, "CEILING"), push (a, PID::limGain, "PUSH"), midHz (a, PID::eqMidHz, "MID HZ")
    {
        for (juce::Component* c : std::initializer_list<juce::Component*> { &wave, &arpMode, &arpRate, &arpOct, &arpGate, &arpAccent, &arpSlide, &arpLatch,
                 &lfoShape, &lfoSync, &lfoRate, &lfoTarget, &lfoDepth, &chRate, &chDepth, &chMix, &level, &ceil, &push, &midHz })
            addAndMakeVisible (c);
        setSize (760, 470);
    }
    void paint (juce::Graphics& g) override
    {
        using namespace psycol;
        g.fillAll (juce::Colour (0xff0c1220));
        g.setFont (PsyLookAndFeel::mono (13.0f, true));
        const char* names[5] = { "OSCILLATOR", "ARPEGGIATOR", "LFO", "CHORUS + EQ", "OUTPUT" };
        for (int i = 0; i < 5; ++i)
        {
            g.setColour (blue); g.drawText (names[i], 12, 8 + i * 92, 200, 16, juce::Justification::centredLeft);
            g.setColour (silverEdge.withAlpha (0.5f)); g.drawHorizontalLine (26 + i * 92, 12.0f, (float) getWidth() - 12.0f);
        }
    }
    void resized() override
    {
        auto row = [&] (int i) { return juce::Rectangle<int> (12, 30 + i * 92, getWidth() - 24, 62); };
        auto place = [] (juce::Rectangle<int> r, std::initializer_list<std::pair<juce::Component*, float>> items)
        {
            float tot = 0; for (auto& it : items) tot += it.second;
            float x = (float) r.getX();
            for (auto& it : items) { const int w = juce::roundToInt ((float) r.getWidth() * it.second / tot); if (it.first != nullptr) it.first->setBounds ((int) x, r.getY(), w, r.getHeight()); x += (float) w; }
        };
        place (row (0), { { &wave, 1.0f }, { nullptr, 0.0f } });
        place (row (1), { { &arpMode, 1.4f }, { &arpRate, 1.1f }, { &arpOct, 1.0f }, { &arpGate, 1.0f }, { &arpAccent, 1.4f }, { &arpSlide, 1.4f }, { &arpLatch, 1.0f } });
        place (row (2), { { &lfoShape, 1.1f }, { &lfoSync, 1.1f }, { &lfoRate, 1.0f }, { &lfoTarget, 1.2f }, { &lfoDepth, 1.0f } });
        place (row (3), { { &chRate, 1.0f }, { &chDepth, 1.0f }, { &chMix, 1.0f }, { &midHz, 1.0f } });
        place (row (4), { { &level, 1.0f }, { &ceil, 1.0f }, { &push, 1.0f }, { nullptr, 1.0f } });
    }
private:
    ChoiceBox wave, arpMode, arpRate;  Knob arpOct, arpGate;  ChoiceBox arpAccent, arpSlide;  ToggleBox arpLatch;
    ChoiceBox lfoShape, lfoSync;  Knob lfoRate;  ChoiceBox lfoTarget;  Knob lfoDepth;
    Knob chRate, chDepth, chMix, level, ceil, push, midHz;
};

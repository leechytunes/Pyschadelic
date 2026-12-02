#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/PsyLookAndFeel.h"
#include "UI/Widgets.h"

// Everything is laid out on a fixed 1440 x 1000 "content" panel; the SETTINGS menu scales that panel to
// 100 / 75 / 50 / 25 % and the plugin window resizes to match.
class PsychedelicEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsychedelicEditor (PsychedelicProcessor&);
    ~PsychedelicEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int kBaseW = 1440, kBaseH = 1000;

private:
    struct Canvas : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    void timerCallback() override;
    void paintContent (juce::Graphics&);
    void layoutContent();
    void applyGuiScale();
    void audition();                       // start the pattern preview if AUTO-PLAY is on
    void tool (PsychedelicProcessor::PatternTool t);

    void refreshUserPresets();
    int  totalPresets() const { return Presets::numFactory() + userFiles.size(); }
    void showPresetMenu();
    void showSettingsMenu();
    void loadPresetByIndex (int index);
    void stepPreset (int delta);
    void saveUserPresetDialog();

    // pattern bar
    void showPatternMenu();
    void loadPatternByIndex (int index);
    void stepPattern (int delta);
    void showCopyMenu();
    void showEditMenu();
    void showRandomMenu();
    void doRandomise (psy::RandomMode mode);
    int  favouriteKey() const;
    void updateHeart();
    void flashSection (Section* s) { flashSec = s; flashLevel = 1.0f; }

    // effect panels
    void setFxTab (int tab);
    void showFxPresetMenu();
    void showFxEditMenu();
    void applyFxPreset (int tab, int index);
    void togglePar (const char* id);
    bool parOn (const char* id) const { return proc.apvts.getRawParameterValue (id)->load() > 0.5f; }

    PsychedelicProcessor& proc;
    PsyLookAndFeel laf;
    Canvas content;

    // panels
    Section secNav { "", false }, secOsc { "OSCILLATOR" }, secFilter { "FILTER" }, secEnv { "ENVELOPE" },
            secDist { "DISTORTION", false }, secMode { "" }, secKeys { "", false }, secSeq { "", false };
    TabbedPanel tpFx, tpEq;                                        // REVERB | DELAY   and   EQ | LIMITER

    IconButton navOsc { "OSC", IconButton::Icon::Sine }, navFilter { "FILTER", IconButton::Icon::FilterIc },
               navEnv { "ENV", IconButton::Icon::Env }, navSeq { "SEQ", IconButton::Icon::Grid };

    Knob tune, sub;
    Knob cutoff, res;  FilterDisplay filterDisplay;
    Knob envmod, attack, decay, accent, slide;
    ChoiceBox distModel;  Knob drive, distTone, distMix, distLowCut;
    ModeDial playMode;
    // reverb | delay tab
    Knob revPre, revEL, revSize, revMix;
    ChoiceBox dlySync;  Knob dlyTime, dlyFb, dlyMix;
    IconButton fxFolder { "", IconButton::Icon::Folder }, fxPreset { "- Init -", IconButton::Icon::None, true }, fxEdit { "EDIT", IconButton::Icon::Pencil };
    int fxTab = 0;
    juce::String fxName[2] { "- Init -", "- Init -" };
    // EQ | limiter
    Knob eqLow, eqMid, eqHigh, limThresh, limRel;

    // sequencer panel
    IconButton seqTab { "SEQUENCER", IconButton::Icon::Grid }, patPrev { "", IconButton::Icon::Prev }, patNext { "", IconButton::Icon::Next },
               patName { "Best Served with Beat", IconButton::Icon::None, true },
               heartBtn { "", IconButton::Icon::Heart }, copyBtn { "", IconButton::Icon::Copy }, shuffleBtn { "", IconButton::Icon::Shuffle },
               editBtn { "EDIT", IconButton::Icon::Pencil }, randBtn { "RANDOM", IconButton::Icon::Dice };
    juce::TextButton playBtn { "PLAY PATTERN" };
    MiniSlider tempo, seqLen, swing, gate, transpose;
    juce::TextButton saveMidiBtn { "SAVE .MID" };
    juce::TextButton autoBtn { "AUTO-PLAY" };
    juce::TextButton syncBtn { "HOST BPM" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach;
    juce::TextButton abA { "A" }, abB { "B" };
    PatternEditor patternEditor;
    MidiDragPad midiPad;
    MidiLed midiLed;
    bool pianoView = false;
    juce::String patternName { "Best Served with Beat" };
    int patternIndex = -1;                                         // factory pattern number, or -1
    int lastMidiCount = 0;
    float midiFlash = 0.0f;
    std::unique_ptr<juce::FileChooser> chooser, presetChooser;

    // keyboard
    IconButton keysBtn { "TEST KEYS", IconButton::Icon::Keys }, octUpBtn { "", IconButton::Icon::Up }, octDnBtn { "", IconButton::Icon::Down };
    juce::Label octLabel;
    juce::MidiKeyboardComponent keyboard;
    int keyLow = 24;
    void shiftKeys (int semis);

    // header
    MushroomLogo logo;
    ScopeDisplay scope;
    juce::TooltipWindow tooltipWindow { this, 450 };            // hover hints on every control
    void applyTips();
    void showQuickStart();
    juce::TextButton presetBtn { "SELECT PRESET" }, prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, settingsBtn { "SETTINGS" };
    juce::Array<juce::File> userFiles;
    int scalePct = 100;
    int currentPreset = -1;                                      // 0..119 factory, 120+ user
    juce::Rectangle<int> titleArea;
    std::vector<Section*> allSections;
    Section* flashSec = nullptr;  float flashLevel = 0.0f;
    bool lastEq = true, lastLim = true, lastDist = true;
    float phase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsychedelicEditor)
};

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/PsyLookAndFeel.h"
#include "UI/Widgets.h"

// Everything is laid out on a fixed 1440 x 960 "content" panel; the SETTINGS menu scales that panel to
// 100 / 75 / 50 / 25 % and the plugin window resizes to match.
class PsychedelicEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsychedelicEditor (PsychedelicProcessor&);
    ~PsychedelicEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int kBaseW = 1440, kBaseH = 960;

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
    void layoutRow (juce::Rectangle<int> row, std::initializer_list<std::pair<Section*, float>> parts);

    PsychedelicProcessor& proc;
    PsyLookAndFeel laf;
    Canvas content;

    // panels
    Section secOsc { "OSCILLATOR" }, secFilter { "FILTER" }, secEnv { "ENVELOPE" },
            secDist { "DISTORTION" }, secEq { "EQ" }, secChorus { "CHORUS" },
            secDelay { "DELAY" }, secReverb { "REVERB" }, secOut { "LIMITER & OUTPUT" },
            secLfo { "LFO" }, secArp { "ARPEGGIATOR" },
            secSeq { "SEQUENCER", false };

    ChoiceBox wave;  Knob tune, sub;
    Knob cutoff, res;  FilterDisplay filterDisplay;
    Knob envmod, decay, accent, slide;
    ChoiceBox distModel;  Knob drive, distTone, distMix;
    Knob eqLow, eqMid, eqMidHz, eqHigh;
    Knob chRate, chDepth, chMix;
    ChoiceBox lfoShape, lfoSync, lfoTarget;  Knob lfoRate, lfoDepth;
    // arpeggiator
    ToggleBox arpOn;  ChoiceBox arpMode, arpRate;  Knob arpOct, arpGate;  ChoiceBox arpAccent, arpSlide;  ToggleBox arpLatch;
    ChoiceBox dlySync;  Knob dlyTime, dlyFb, dlyMix;
    Knob revSize, revDamp, revMix;
    Knob level;  ToggleBox limOn;  Knob limGain, limCeil;

    // sequencer panel
    juce::TextButton playBtn { "PLAY PATTERN" };
    MiniSlider tempo, seqLen, swing, gate, transpose;
    juce::TextButton stepBtn { "STEP" }, pianoBtn { "PIANO" }, clearBtn { "CLEAR" };
    juce::TextButton rndBtn { "RANDOMISE" }, rndSound { "SOUND" }, rndPattern { "PATTERN" }, rndBoth { "BOTH" };
    juce::TextButton saveMidiBtn { "SAVE .MID" };
    juce::TextButton autoBtn { "AUTO-PLAY" };
    juce::TextButton keySeqBtn { "KEYS = PATTERN" };
    juce::TextButton syncBtn { "HOST BPM" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keySeqAttach;
    // pattern tools
    juce::Label toolsLabel { {}, "PATTERN TOOLS" }, keysLabel { {}, "TEST KEYS" };
    juce::TextButton abA { "A" }, abB { "B" };
    juce::TextButton rotL { "< ROT" }, rotR { "ROT >" }, octDn { "OCT -" }, octUp { "OCT +" }, semiDn { "-1 ST" }, semiUp { "+1 ST" },
                     revBtn { "REVERSE" }, invBtn { "INVERT" }, dblBtn { "x2" }, halfBtn { "/2" }, mutBtn { "MUTATE" },
                     copyBtn { "COPY" }, pasteBtn { "PASTE" }, undoBtn { "UNDO" };
    juce::MidiKeyboardComponent keyboard;
    PatternEditor patternEditor;
    MidiDragPad midiPad;
    MidiLed midiLed;
    int lastMidiCount = 0;
    float midiFlash = 0.0f;
    std::unique_ptr<juce::FileChooser> chooser, presetChooser;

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
    float phase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsychedelicEditor)
};

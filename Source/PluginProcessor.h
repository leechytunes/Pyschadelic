#pragma once
#include <JuceHeader.h>
#include "Parameters.h"
#include "Performer.h"
#include "Sequencer.h"
#include "Randomizer.h"
#include "Presets.h"
#include "MidiExport.h"
#include "PatternTools.h"
#include "Modulation.h"
#include "Arp.h"

class PsychedelicProcessor : public juce::AudioProcessor
{
public:
    PsychedelicProcessor();
    ~PsychedelicProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Psychedelic"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- shared with the editor --------------------------------------------
    juce::AudioProcessorValueTreeState apvts;
    psy::Pattern pattern;

    // Pattern PREVIEW. The internal sequencer only ever runs when this is on - the host transport
    // (pressing play in Ableton) never starts it. Not saved with the project, always starts off.
    std::atomic<bool> previewOn { false };

    std::atomic<int>   currentStep { -1 };
    static constexpr int kScopeSize = 1024;
    std::array<std::atomic<float>, kScopeSize> scope {};
    std::atomic<int>   scopeWrite { 0 };
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<double> lastBpm { 125.0 };
    std::atomic<int>   midiActivity { 0 };               // counts incoming note-ons (editor shows an indicator)

    // On-screen test keyboard: lets you hear the sound (and the arpeggiator) without any MIDI track.
    juce::MidiKeyboardState keyboardState;

    // AUTO-PLAY: pressing a preset or RANDOMISE starts the pattern audition right away (remembered between sessions).
    std::atomic<bool> autoAudition { true };
    std::atomic<bool> welcomeSeen { false };      // the quick-start card is shown once, the first time the plugin opens
    void markWelcomeSeen() { welcomeSeen.store (true); saveSettings(); }
    void startAudition()  { previewOn.store (true); }
    void setAutoAudition (bool on);

    // pattern tools (all undoable; they never touch the sound)
    enum class PatternTool { RotateLeft, RotateRight, OctaveUp, OctaveDown, SemiUp, SemiDown, Reverse, Invert, Double, Halve, Mutate };
    void applyPatternTool (PatternTool tool);
    void copyPattern();
    void pastePattern();
    bool canPaste() const { return ! clipboardText.empty(); }
    void pushUndo();
    void undoPattern();
    bool canUndo() const { return ! undoStack.empty(); }
    void dropLastUndo() { if (! undoStack.empty()) undoStack.pop_back(); }

    // sound <-> parameters
    psy::Patch readPatch() const;
    void applyPatch (const psy::Patch&);

    // presets
    void loadFactoryPreset (int index);
    void loadFactoryPattern (int index);                       // pattern only - the sound is left alone
    bool isFavourite (int presetIndex) const { return std::find (favourites.begin(), favourites.end(), presetIndex) != favourites.end(); }
    void toggleFavourite (int presetIndex);
    const std::vector<int>& getFavourites() const { return favourites; }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& file);
    static juce::File getUserPresetFolder();
    static juce::File getLegacyPresetFolder();

    // A/B compare: two full snapshots of the sound + pattern. Switching saves where you are and loads the other.
    int  getActiveSlot() const { return abActive; }
    void switchSlot (int slot);

    // randomizer
    void randomise (psy::RandomMode mode);

    // GUI size setting (100 / 75 / 50 / 25), remembered between sessions
    int  getGuiScalePercent() const { return guiScalePercent; }
    bool isGuiScaleAutomatic() const { return guiScaleAuto; }       // true until the person picks a size in SETTINGS
    void setGuiScalePercent (int percent);

    bool writePatternMidi (const juce::File& file) const;
    void setParam (const juce::String& id, float realValue);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    static juce::File settingsFile();
    void saveSettings() const;
    void loadSettings();

    psy::Performer performer;                            // MIDI + pattern preview -> synth (pure C++, unit tested)
    std::vector<psy::MidiEvent> midiEvents;              // reused every block, no allocation on the audio thread
    double sampleRateHz = 44100.0;
    std::vector<int> favourites;                         // factory preset numbers marked with the heart
    int guiScalePercent = 100;
    bool guiScaleAuto = true;
    std::unique_ptr<juce::XmlElement> abState[2];
    int abActive = 0;
    // click-free preset changes: the output is eased to silence for a few ms while the new settings are applied
    std::atomic<float> duckTarget { 1.0f };
    float duckGain = 1.0f;
    struct FadeScope
    {
        explicit FadeScope (PsychedelicProcessor& p) : proc (p) { proc.duckTarget.store (0.0f); juce::Thread::sleep (20); }
        ~FadeScope() { proc.duckTarget.store (1.0f); }
        PsychedelicProcessor& proc;
    };
    std::vector<std::string> undoStack;                  // earlier patterns (+ length), newest last
    std::string clipboardText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsychedelicProcessor)
};

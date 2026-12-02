#include "PluginEditor.h"

namespace
{
struct ReverbPreset { const char* name; float pre, el, size, damp, mix; };
struct DelayPreset  { const char* name; int sync; float time, fb, mix; };
const ReverbPreset kReverbPresets[] = {
    { "- Init -",       0.0f, 0.50f, 0.60f, 0.50f, 0.10f },
    { "Tight Room",     0.0f, 0.30f, 0.25f, 0.60f, 0.12f },
    { "Bright Plate",  10.0f, 0.55f, 0.50f, 0.30f, 0.20f },
    { "Warehouse Hall",25.0f, 0.70f, 0.80f, 0.55f, 0.28f },
    { "Dark Cave",     40.0f, 0.80f, 0.95f, 0.80f, 0.35f },
    { "Gated Slap",     5.0f, 0.20f, 0.35f, 0.50f, 0.30f },
    { "Wide Wash",     30.0f, 0.90f, 0.90f, 0.35f, 0.42f } };
const DelayPreset kDelayPresets[] = {
    { "- Init -",         0, 300.0f, 0.40f, 0.15f },
    { "Dotted Dub",       3, 300.0f, 0.55f, 0.32f },
    { "Slapback",         0, 110.0f, 0.15f, 0.25f },
    { "Long Ping",        4, 300.0f, 0.60f, 0.28f },
    { "Tight 16th",       1, 300.0f, 0.30f, 0.20f },
    { "Eighth Echo",      2, 300.0f, 0.45f, 0.24f } };
}

PsychedelicEditor::PsychedelicEditor (PsychedelicProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      tune (p.apvts, PID::tune, "TUNE"), sub (p.apvts, PID::sub, "SUB"),
      cutoff (p.apvts, PID::cutoff, "CUTOFF"), res (p.apvts, PID::res, "RESO"), filterDisplay (p.apvts),
      envmod (p.apvts, PID::envmod, "ENV MOD"), attack (p.apvts, PID::attack, "ATTACK"), decay (p.apvts, PID::decay, "DECAY"),
      accent (p.apvts, PID::accent, "ACCENT"), slide (p.apvts, PID::slide, "SLIDE"),
      distModel (p.apvts, PID::driveMode, "MODEL"), drive (p.apvts, PID::drive, "DRIVE"),
      distTone (p.apvts, PID::distTone, "TONE"), distMix (p.apvts, PID::distMix, "MIX"), distLowCut (p.apvts, PID::distLowCut, "LOW CUT"),
      playMode (p.apvts, PID::playMode, "PLAY MODE"),
      revPre (p.apvts, PID::revPre, "PREDELAY"), revEL (p.apvts, PID::revEL, "EARLY/LATE"), revSize (p.apvts, PID::revSize, "FEEDBACK"), revMix (p.apvts, PID::revMix, "MIX"),
      dlySync (p.apvts, PID::dlySync, "SYNC"), dlyTime (p.apvts, PID::dlyTime, "TIME"), dlyFb (p.apvts, PID::dlyFb, "FEEDBACK"), dlyMix (p.apvts, PID::dlyMix, "MIX"),
      eqLow (p.apvts, PID::eqLow, "LOW"), eqMid (p.apvts, PID::eqMid, "MID"), eqHigh (p.apvts, PID::eqHigh, "HIGH"),
      limThresh (p.apvts, PID::limThresh, "THRESH"), limRel (p.apvts, PID::limRel, "RELEASE"),
      tempo (p.apvts, PID::tempo, "TEMPO"), seqLen (p.apvts, PID::seqLen, "LENGTH"), swing (p.apvts, PID::swing, "SWING"),
      gate (p.apvts, PID::gate, "GATE"), transpose (p.apvts, PID::transpose, "TRANSPOSE"),
      patternEditor (p), midiPad (p), midiLed(), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard), scope (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);
    content.onPaint = [this] (juce::Graphics& g) { paintContent (g); };

    // ---- panels --------------------------------------------------------------------------------
    secOsc.addChild (tune); secOsc.addChild (sub);
    secFilter.addChild (cutoff); secFilter.addChild (res); secFilter.addChild (filterDisplay, 2.3f);
    secEnv.addChild (envmod); secEnv.addChild (attack); secEnv.addChild (decay); secEnv.addChild (accent); secEnv.addChild (slide);
    secDist.addChild (distModel); secDist.addChild (drive); secDist.addChild (distLowCut); secDist.addChild (distTone); secDist.addChild (distMix);
    distModel.setMaxBoxWidth (190);
    secMode.addChild (playMode);
    for (auto* s : { &secOsc, &secFilter, &secEnv }) s->setLedTitle();                       // plain "active" LEDs
    secDist.setLedTitle ([this] { return parOn (PID::distOn); }, [this] { togglePar (PID::distOn); });

    allSections = { &secNav, &secOsc, &secFilter, &secEnv, &secDist, &secMode, &tpFx, &tpEq, &secKeys, &secSeq };
    for (auto* s : allSections) content.addAndMakeVisible (s);

    // left navigation buttons: click one to light up the matching panel
    for (auto* b : { &navOsc, &navFilter, &navEnv, &navSeq }) secNav.addAndMakeVisible (b);
    navOsc.setToggleState (true, juce::dontSendNotification);
    navOsc.onClick    = [this] { flashSection (&secOsc); };
    navFilter.onClick = [this] { flashSection (&secFilter); };
    navEnv.onClick    = [this] { flashSection (&secEnv); };
    navSeq.onClick    = [this] { flashSection (&secSeq); };

    // reverb | delay tabs (pick the one you see) and eq | limiter tabs (switch each on or off)
    for (juce::Component* c : std::initializer_list<juce::Component*> { &revPre, &revEL, &revSize, &revMix, &dlySync, &dlyTime, &dlyFb, &dlyMix, &fxFolder, &fxPreset, &fxEdit })
        tpFx.addAndMakeVisible (c);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &eqLow, &eqMid, &eqHigh, &limThresh, &limRel })
        tpEq.addAndMakeVisible (c);
    tpFx.setGlowOutline (true);  tpEq.setGlowOutline (true);
    tpFx.setTabs ({ "REVERB", [this] { return fxTab == 0; }, [this] { setFxTab (0); } },
                  { "DELAY",  [this] { return fxTab == 1; }, [this] { setFxTab (1); } });
    tpEq.setTabs ({ "EQ",      [this] { return parOn (PID::eqOn); },  [this] { togglePar (PID::eqOn); } },
                  { "LIMITER", [this] { return parOn (PID::limOn); }, [this] { togglePar (PID::limOn); } });
    fxFolder.onClick = [this] { showFxPresetMenu(); };
    fxPreset.onClick = [this] { showFxPresetMenu(); };
    fxEdit.onClick   = [this] { showFxEditMenu(); };
    setFxTab (0);

    // ---- sequencer panel -----------------------------------------------------------------------
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &seqTab, &patPrev, &patName, &patNext, &heartBtn, &copyBtn, &shuffleBtn, &editBtn, &randBtn,
             &playBtn, &autoBtn, &syncBtn, &tempo, &seqLen, &swing, &gate, &transpose, &midiPad, &saveMidiBtn, &midiLed, &patternEditor })
        content.addAndMakeVisible (c);
    seqTab.setToggleState (true, juce::dontSendNotification);
    seqTab.setInterceptsMouseClicks (false, false);

    patPrev.onClick   = [this] { stepPattern (-1); };
    patNext.onClick   = [this] { stepPattern (+1); };
    patName.onClick   = [this] { showPatternMenu(); };
    heartBtn.setClickingTogglesState (false);
    heartBtn.onClick  = [this] { const int k = favouriteKey(); if (k >= 0) { proc.toggleFavourite (k); updateHeart(); } };
    copyBtn.onClick   = [this] { showCopyMenu(); };
    shuffleBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Mutate); patternName = "Mutated pattern"; patName.setButtonText (patternName); patternIndex = -1; updateHeart(); };
    editBtn.onClick   = [this] { showEditMenu(); };
    randBtn.onClick   = [this] { showRandomMenu(); };

    // AUTO-PLAY: choosing a preset / pressing RANDOM / using a pattern tool starts the audition by itself
    autoBtn.setClickingTogglesState (true);
    autoBtn.setToggleState (proc.autoAudition.load(), juce::dontSendNotification);
    autoBtn.onClick = [this] { proc.setAutoAudition (autoBtn.getToggleState()); };

    // HOST BPM: on = follow the project tempo (Ableton), off = the TEMPO slider sets the speed
    syncBtn.setClickingTogglesState (true);
    syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, PID::tempoSync, syncBtn);

    // PLAY PATTERN = the only way to start the internal sequencer (Ableton's play button does NOT)
    playBtn.setClickingTogglesState (true);
    playBtn.onClick = [this]
    {
        proc.previewOn.store (playBtn.getToggleState());
        playBtn.setButtonText (playBtn.getToggleState() ? "STOP" : "PLAY PATTERN");
    };

    saveMidiBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Save pattern as MIDI",
            juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ("Psychedelic Pattern.mid"), "*.mid");
        juce::Component::SafePointer<PsychedelicEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (safe.getComponent() != nullptr && f != juce::File())
                                      safe->proc.writePatternMidi (f.withFileExtension ("mid"));
                              });
    };

    // ---- on-screen test keyboard ---------------------------------------------------------------
    for (juce::Component* c : std::initializer_list<juce::Component*> { &keysBtn, &octUpBtn, &octDnBtn, &octLabel, &keyboard })
        content.addAndMakeVisible (c);
    keysBtn.setInterceptsMouseClicks (false, false);
    octUpBtn.onClick = [this] { shiftKeys (+12); };
    octDnBtn.onClick = [this] { shiftKeys (-12); };
    octLabel.setJustificationType (juce::Justification::centred);
    octLabel.setFont (PsyLookAndFeel::mono (13.0f, true));
    octLabel.setColour (juce::Label::textColourId, psycol::text);
    keyboard.setAvailableRange (12, 108);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setVelocity (0.85f, true);                           // click low on a key for an accent (velocity >= 110)
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff2f4f8));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff07090f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, psycol::blue.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, psycol::blue.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, psycol::silverEdge);
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, psycol::ink);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.4f));
    shiftKeys (0);
    setWantsKeyboardFocus (true);

    // ---- header --------------------------------------------------------------------------------
    for (juce::Component* c : std::initializer_list<juce::Component*> { &logo, &scope, &presetBtn, &prevBtn, &nextBtn, &saveBtn, &settingsBtn, &abA, &abB })
        content.addAndMakeVisible (c);
    for (auto* b : { &abA, &abB }) { b->setClickingTogglesState (true); b->setRadioGroupId (7); }
    abA.setToggleState (proc.getActiveSlot() == 0, juce::dontSendNotification);
    abB.setToggleState (proc.getActiveSlot() == 1, juce::dontSendNotification);
    abA.onClick = [this] { if (abA.getToggleState()) proc.switchSlot (0); };
    abB.onClick = [this] { if (abB.getToggleState()) proc.switchSlot (1); };
    refreshUserPresets();
    presetBtn.onClick   = [this] { showPresetMenu(); };
    prevBtn.onClick     = [this] { stepPreset (-1); };
    nextBtn.onClick     = [this] { stepPreset (+1); };
    saveBtn.onClick     = [this] { saveUserPresetDialog(); };
    settingsBtn.onClick = [this] { showSettingsMenu(); };

    setResizable (false, false);
    applyTips();
    applyGuiScale();
    startTimerHz (30);
    updateHeart();
    if (! proc.welcomeSeen.load())                                  // first time ever: show the quick-start card once
    {
        proc.markWelcomeSeen();
        juce::Component::SafePointer<PsychedelicEditor> safe (this);
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->showQuickStart(); });
    }
}


PsychedelicEditor::~PsychedelicEditor()
{
    setLookAndFeel (nullptr);
}

// ---------------------------------------------------------------------------------------------------
// GUI size
// ---------------------------------------------------------------------------------------------------
void PsychedelicEditor::applyGuiScale()
{
    scalePct = proc.getGuiScalePercent();
    if (proc.isGuiScaleAutomatic())                       // nothing chosen yet: use the biggest size that fits this screen
    {
        scalePct = 25;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        {
            const auto area = d->userArea;
            for (int pct : { 100, 75, 50 })
                if (kBaseW * pct / 100 <= area.getWidth() - 20 && kBaseH * pct / 100 <= area.getHeight() - 45) { scalePct = pct; break; }
        }
        else scalePct = 75;
    }
    const float s = (float) scalePct / 100.0f;
    setSize (juce::roundToInt ((float) kBaseW * s), juce::roundToInt ((float) kBaseH * s));
}

void PsychedelicEditor::resized()
{
    const float s = (float) getWidth() / (float) kBaseW;
    content.setTransform (juce::AffineTransform());
    content.setBounds (0, 0, kBaseW, kBaseH);
    content.setTransform (juce::AffineTransform::scale (s));
    layoutContent();
}


// ---------------------------------------------------------------------------------------------------
// Presets: 6 factory folders (20 each) + USER folder
// ---------------------------------------------------------------------------------------------------
void PsychedelicEditor::refreshUserPresets()
{
    userFiles.clear();
    auto add = [this] (const juce::File& dir)
    {
        if (dir.isDirectory())
            for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.psy;*.pysch")) userFiles.addIfNotAlreadyThere (f);   // .pysch = older saves
    };
    add (PsychedelicProcessor::getUserPresetFolder());
    add (PsychedelicProcessor::getLegacyPresetFolder());      // presets saved by earlier versions still show up
    userFiles.sort();
}

void PsychedelicEditor::loadPresetByIndex (int idx)
{
    const int nf = Presets::numFactory();
    if (idx < 0 || idx >= totalPresets()) return;

    juce::String label;
    if (idx < nf)
    {
        proc.loadFactoryPreset (idx);
        label = juce::String (Presets::categoryName (Presets::categoryOf (idx))) + "  >  " + Presets::factory (idx).name;
    }
    else
    {
        const auto f = userFiles[idx - nf];
        if (! proc.loadUserPreset (f)) return;
        label = "User  >  " + f.getFileNameWithoutExtension();
    }
    currentPreset = idx;
    presetBtn.setButtonText (label.toUpperCase());
    if (idx < nf) { patternName = Presets::factory (idx).name; patternIndex = Presets::factory (idx).pattern; }
    else          { patternName = userFiles[idx - nf].getFileNameWithoutExtension(); patternIndex = -1; }
    patName.setButtonText (patternName);
    updateHeart();
    audition();
}

void PsychedelicEditor::showPresetMenu()
{
    refreshUserPresets();
    juce::PopupMenu menu;
    const int per = Presets::perCategory();

    for (int c = 0; c < Presets::numCategories(); ++c)
    {
        juce::PopupMenu folder;
        for (int k = 0; k < per; ++k)
        {
            const int idx = c * per + k;
            folder.addItem (idx + 1, Presets::factory (idx).name, true, idx == currentPreset);
        }
        menu.addSubMenu (Presets::categoryName (c), folder);
    }

    juce::PopupMenu user;                                          // always shown, even when empty
    if (userFiles.isEmpty()) user.addItem (-1, "(no saved presets yet - press SAVE)", false, false);
    for (int i = 0; i < userFiles.size(); ++i)
        user.addItem (1001 + i, userFiles[i].getFileNameWithoutExtension(), true, Presets::numFactory() + i == currentPreset);
    user.addSeparator();
    user.addItem (2001, "Open user preset folder...");
    menu.addSeparator();
    menu.addSubMenu ("USER", user);

    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBtn).withMinimumWidth (presetBtn.getWidth()),
                        [safe] (int result)
                        {
                            if (safe.getComponent() == nullptr || result <= 0) return;
                            if (result == 2001)
                            {
                                auto dir = PsychedelicProcessor::getUserPresetFolder();
                                dir.createDirectory();
                                dir.revealToUser();
                            }
                            else if (result >= 1001) safe->loadPresetByIndex (Presets::numFactory() + (result - 1001));
                            else                     safe->loadPresetByIndex (result - 1);
                        });
}

void PsychedelicEditor::stepPreset (int delta)
{
    refreshUserPresets();
    const int n = totalPresets();
    if (n <= 0) return;
    const int idx = (currentPreset < 0) ? (delta > 0 ? 0 : n - 1) : (currentPreset + delta + n) % n;
    loadPresetByIndex (idx);
}

// SAVE: a native "save as" box opens inside the USER PRESET FOLDER; type a name.
void PsychedelicEditor::saveUserPresetDialog()
{
    auto folder = PsychedelicProcessor::getUserPresetFolder();
    folder.createDirectory();
    presetChooser = std::make_unique<juce::FileChooser> ("Save preset - type a name", folder.getChildFile ("My Preset.psy"), "*.psy");

    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    presetChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                    | juce::FileBrowserComponent::warnAboutOverwriting,
                                [safe] (const juce::FileChooser& fc)
                                {
                                    if (safe.getComponent() == nullptr) return;
                                    const auto f = fc.getResult();
                                    if (f == juce::File()) return;
                                    const auto name = f.getFileNameWithoutExtension();
                                    if (! safe->proc.saveUserPreset (name)) return;

                                    safe->refreshUserPresets();
                                    const auto legal = juce::File::createLegalFileName (name);
                                    for (int i = 0; i < safe->userFiles.size(); ++i)
                                        if (safe->userFiles[i].getFileNameWithoutExtension() == legal)
                                            safe->currentPreset = Presets::numFactory() + i;
                                    safe->presetBtn.setButtonText (("User  >  " + name).toUpperCase());
                                });
}



void PsychedelicEditor::applyTips()
{
    // plain-English hover hints (shown after resting the mouse on a control for half a second)
    tune.setTip ("Fine tune the whole sound up or down in semitones.");
    sub.setTip ("Adds a deep note one octave below for extra weight.");
    cutoff.setTip ("How open the filter is. Low = dark and muffled, high = bright. This is the main acid knob.");
    res.setTip ("Resonance: the squelchy whistle at the filter cutoff. Turn it up for the classic 303 'wow'.");
    envmod.setTip ("How far each note sweeps the filter open. More = more squelch on every note.");
    attack.setTip ("How fast each note fades in. Tiny = snappy and punchy (a real 303 is about 3 ms). Longer = softer, swelling notes.");
    decay.setTip ("How quickly the filter closes again after each note. Short = tight and plucky, long = open and sweeping.");
    accent.setTip ("How hard accented notes hit (louder, brighter, snappier). Accents are the starred steps in your pattern.");
    slide.setTip ("Glide time between notes that are linked with a slide. 303s use about 60 ms.");
    distModel.setTip ("Pick the distortion flavour. Soft ones add warmth, harder ones add grit and bite. Click the light next to DISTORTION to switch it off.");
    drive.setTip ("How hard the sound is pushed into the distortion.");
    distLowCut.setTip ("Trims the bass before the distortion so the overdrive bites and stays tight. Far left = off.");
    distTone.setTip ("Darkens or brightens the distortion. Turn down if it sounds harsh.");
    distMix.setTip ("Blend between the clean sound and the distorted sound.");
    revPre.setTip ("Gap between the dry sound and the start of the reverb. A little predelay keeps the hits clear.");
    revEL.setTip ("Balance between the early echoes (left, a small room) and the long smooth tail (right, a big hall).");
    revSize.setTip ("How long the reverb rings out. More = a longer tail.");
    revMix.setTip ("How much reverb you hear. Zero = off.");
    dlySync.setTip ("Free = use TIME. Other settings lock the echoes to your DAW's tempo.");
    dlyTime.setTip ("Echo time (when SYNC is Free).");
    dlyFb.setTip ("How many times the echo repeats.");
    dlyMix.setTip ("How much echo you hear. Zero = off.");
    eqLow.setTip ("Boost or cut the low end.");  eqMid.setTip ("Boost or cut the middle range.");  eqHigh.setTip ("Boost or cut the top end.");
    limThresh.setTip ("Limiter threshold. Lower = the sound is pushed harder into the limiter: louder, thicker, more squashed.");
    limRel.setTip ("How quickly the limiter lets go after a loud hit. Short = punchy and lively, long = smooth and glued.");
    playMode.setTip ("EXT: keys and MIDI play notes normally. SEQ: hold a key and the pattern plays at that pitch. ARP: held notes are arpeggiated (arp options are in SETTINGS > More sound settings).");
    tempo.setTip ("Pattern speed. Only used when HOST BPM is off.");
    seqLen.setTip ("How many steps the pattern has before it loops (1 to 16).");
    swing.setTip ("Pushes every second step late for a shuffled, groovy feel.");
    gate.setTip ("How long each note rings before it is cut.");
    transpose.setTip ("Move the whole pattern up or down in semitones.");
    syncBtn.setTooltip ("ON: the pattern follows your DAW's tempo. OFF: the TEMPO slider sets the speed.");
    playBtn.setTooltip ("Hear the pattern inside the plugin. Press again (or the space bar) to stop. Your DAW's play button does not start this.");
    autoBtn.setTooltip ("ON: the pattern starts playing by itself whenever you pick a preset or press RANDOM.");
    patName.setTooltip ("Pick any of the 120 factory patterns. This changes the notes only, not the sound.");
    patPrev.setTooltip ("Previous pattern.");  patNext.setTooltip ("Next pattern.");
    heartBtn.setTooltip ("Mark this pattern as a favourite. Favourites are listed at the top of the pattern menu.");
    copyBtn.setTooltip ("Copy, paste, undo or clear the pattern.");
    shuffleBtn.setTooltip ("Make small random changes to the pattern.");
    editBtn.setTooltip ("Pattern tools: switch between step and piano views, rotate, octave shift, reverse, invert, double or halve.");
    randBtn.setTooltip ("Make something new: pick sound + pattern, sound only or pattern only.");
    midiPad.setTooltip ("Drag this onto a MIDI track in your DAW to drop the pattern in as a MIDI clip.");
    saveMidiBtn.setTooltip ("Save the pattern as a .mid file you can import anywhere.");
    octUpBtn.setTooltip ("Show the keys one octave higher.");  octDnBtn.setTooltip ("Show the keys one octave lower.");
    fxFolder.setTooltip ("Browse the effect presets.");  fxPreset.setTooltip ("Choose an effect preset for the tab you are looking at.");
    fxEdit.setTooltip ("Reset the effect, or (reverb) pick a darker or brighter tail.");
    navOsc.setTooltip ("Light up the oscillator panel.");  navFilter.setTooltip ("Light up the filter panel.");
    navEnv.setTooltip ("Light up the envelope panel.");    navSeq.setTooltip ("Light up the sequencer panel.");
    presetBtn.setTooltip ("Choose from 120 factory sounds and your saved sounds.");
    prevBtn.setTooltip ("Previous preset.");  nextBtn.setTooltip ("Next preset.");
    saveBtn.setTooltip ("Save your current sound as a preset of your own.");
    settingsBtn.setTooltip ("Window size, auto-play, more sound settings (waveform, arpeggiator, LFO, chorus, output) and the quick-start guide.");
    abA.setTooltip ("Sound A. Switch between A and B to compare two versions of a sound.");
    abB.setTooltip ("Sound B. Switch between A and B to compare two versions of a sound.");
}

void PsychedelicEditor::showQuickStart()
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Welcome to Psychedelic",
        "1.  Pick a sound with the SELECT PRESET button (or the < > arrows). The pattern starts playing by itself.\n\n"
        "2.  Turn the CUTOFF and RESO knobs while it plays. That is the acid sound. The blue ring shows where each knob is set.\n\n"
        "3.  Click the steps in the pattern to change notes. RANDOM and the shuffle button make new ideas, EDIT has pattern tools.\n\n"
        "4.  Happy with it? Drag the DRAG MIDI pad onto a MIDI track in your DAW.\n\n"
        "5.  To play the pattern from a MIDI keyboard, turn the big dial to SEQ and hold a key. EXT plays notes normally, ARP arpeggiates.\n\n"
        "Rest your mouse on any control for a hint. SETTINGS has window size, more sound settings and this guide.");
}

// ---------------------------------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------------------------------
void PsychedelicEditor::showSettingsMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("GUI SIZE");
    for (int pct : { 100, 75, 50, 25 })
        m.addItem (pct, juce::String (pct) + "%", true, scalePct == pct);
    m.addSeparator();
    m.addItem (5001, "More sound settings (waveform, arpeggiator, LFO, chorus, output)...");
    m.addItem (3001, "Auto-play pattern when choosing a preset / randomising", true, proc.autoAudition.load());
    m.addItem (2001, "Open user preset folder...");
    m.addItem (4001, "Quick-start guide...");

    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (settingsBtn),
                     [safe] (int result)
                     {
                         if (safe.getComponent() == nullptr || result <= 0) return;
                         if (result == 5001)
                         {
                             juce::CallOutBox::launchAsynchronously (std::make_unique<ExtraPanel> (safe->proc.apvts),
                                                                     safe->getLocalArea (nullptr, safe->settingsBtn.getScreenBounds()), safe.getComponent());
                         }
                         else if (result == 3001)
                         {
                             safe->proc.setAutoAudition (! safe->proc.autoAudition.load());
                             safe->autoBtn.setToggleState (safe->proc.autoAudition.load(), juce::dontSendNotification);
                         }
                         else if (result == 4001) safe->showQuickStart();
                         else if (result == 2001)
                         {
                             auto dir = PsychedelicProcessor::getUserPresetFolder();
                             dir.createDirectory();
                             dir.revealToUser();
                         }
                         else
                         {
                             safe->proc.setGuiScalePercent (result);
                             safe->applyGuiScale();
                         }
                     });
}

// ---------------------------------------------------------------------------------------------------
// Pattern bar: pattern browser, favourites, copy / edit / random menus
// ---------------------------------------------------------------------------------------------------
int PsychedelicEditor::favouriteKey() const { return patternIndex; }

void PsychedelicEditor::updateHeart()
{
    heartBtn.setEnabled (patternIndex >= 0);
    heartBtn.setToggleState (patternIndex >= 0 && proc.isFavourite (patternIndex), juce::dontSendNotification);
    heartBtn.repaint();
}

void PsychedelicEditor::loadPatternByIndex (int index)
{
    if (index < 0 || index >= Presets::numFactory()) return;
    proc.loadFactoryPattern (index);
    patternIndex = Presets::factory (index).pattern;
    patternName = Presets::factory (index).name;
    patName.setButtonText (patternName);
    updateHeart();
    audition();
}

void PsychedelicEditor::stepPattern (int delta)
{
    const int n = Presets::numFactory();
    const int cur = patternIndex >= 0 ? patternIndex : (currentPreset >= 0 && currentPreset < n ? currentPreset : 0);
    loadPatternByIndex ((cur + delta + n) % n);
}

void PsychedelicEditor::showPatternMenu()
{
    juce::PopupMenu menu;
    const auto& favs = proc.getFavourites();
    if (! favs.empty())
    {
        juce::PopupMenu f;
        for (int v : favs) if (v >= 0 && v < Presets::numFactory()) f.addItem (1001 + v, Presets::factory (v).name, true, v == patternIndex);
        menu.addSubMenu ("Favourites", f);
        menu.addSeparator();
    }
    const int per = Presets::perCategory();
    for (int c = 0; c < Presets::numCategories(); ++c)
    {
        juce::PopupMenu folder;
        for (int k = 0; k < per; ++k)
            folder.addItem (c * per + k + 1, Presets::factory (c * per + k).name, true, c * per + k == patternIndex);
        menu.addSubMenu (Presets::categoryName (c), folder);
    }
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (patName).withMinimumWidth (patName.getWidth()),
                        [safe] (int r) { if (safe.getComponent() == nullptr || r <= 0) return; safe->loadPatternByIndex (r >= 1001 ? r - 1001 : r - 1); });
}

void PsychedelicEditor::showCopyMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Copy pattern");
    m.addItem (2, "Paste pattern", proc.canPaste());
    m.addItem (3, "Undo last change", proc.canUndo());
    m.addSeparator();
    m.addItem (4, "Clear pattern");
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (copyBtn), [safe] (int r)
    {
        if (safe.getComponent() == nullptr || r <= 0) return;
        auto& p = safe->proc;
        if (r == 1) p.copyPattern();
        else if (r == 2) { p.pastePattern(); safe->audition(); }
        else if (r == 3) p.undoPattern();
        else if (r == 4) { p.pushUndo(); p.pattern.clear(); }
    });
}

void PsychedelicEditor::showEditMenu()
{
    using T = PsychedelicProcessor::PatternTool;
    juce::PopupMenu m;
    m.addSectionHeader ("VIEW");
    m.addItem (101, "Step grid", true, ! pianoView);
    m.addItem (102, "Piano roll", true, pianoView);
    m.addSectionHeader ("PATTERN TOOLS");
    m.addItem (1, "Rotate left");   m.addItem (2, "Rotate right");
    m.addItem (3, "Octave down");   m.addItem (4, "Octave up");
    m.addItem (5, "Down 1 semitone"); m.addItem (6, "Up 1 semitone");
    m.addItem (7, "Reverse");       m.addItem (8, "Invert");
    m.addItem (9, "Double length (x2)"); m.addItem (10, "Halve length (/2)");
    m.addItem (11, "Mutate");
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (editBtn), [safe] (int r)
    {
        if (safe.getComponent() == nullptr || r <= 0) return;
        if (r == 101 || r == 102)
        {
            safe->pianoView = (r == 102);
            safe->patternEditor.setView (safe->pianoView ? PatternEditor::View::Piano : PatternEditor::View::Step);
            return;
        }
        static const T tools[] = { T::RotateLeft, T::RotateRight, T::OctaveDown, T::OctaveUp, T::SemiDown, T::SemiUp, T::Reverse, T::Invert, T::Double, T::Halve, T::Mutate };
        safe->tool (tools[juce::jlimit (1, 11, r) - 1]);
    });
}

void PsychedelicEditor::showRandomMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Sound + pattern");
    m.addItem (2, "Sound only");
    m.addItem (3, "Pattern only");
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (randBtn), [safe] (int r)
    {
        if (safe.getComponent() == nullptr || r <= 0) return;
        safe->doRandomise (r == 1 ? psy::RandomMode::Both : (r == 2 ? psy::RandomMode::Sound : psy::RandomMode::Pattern));
    });
}

void PsychedelicEditor::doRandomise (psy::RandomMode mode)
{
    proc.randomise (mode);
    audition();
    const char* what = mode == psy::RandomMode::Sound ? "SOUND" : (mode == psy::RandomMode::Pattern ? "PATTERN" : "SOUND + PATTERN");
    presetBtn.setButtonText (juce::String ("RANDOM ") + what);
    if (mode != psy::RandomMode::Sound) { patternName = "Random pattern"; patternIndex = -1; patName.setButtonText (patternName); updateHeart(); }
    currentPreset = -1;
}

// ---------------------------------------------------------------------------------------------------
// Effect panels
// ---------------------------------------------------------------------------------------------------
void PsychedelicEditor::togglePar (const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }
}

void PsychedelicEditor::setFxTab (int tab)
{
    fxTab = juce::jlimit (0, 1, tab);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &revPre, &revEL, &revSize, &revMix }) c->setVisible (fxTab == 0);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &dlySync, &dlyTime, &dlyFb, &dlyMix }) c->setVisible (fxTab == 1);
    fxPreset.setButtonText (fxName[fxTab]);
    tpFx.repaint();
}

void PsychedelicEditor::applyFxPreset (int tab, int i)
{
    if (tab == 0)
    {
        const auto& r = kReverbPresets[juce::jlimit (0, (int) (sizeof (kReverbPresets) / sizeof (kReverbPresets[0])) - 1, i)];
        proc.setParam (PID::revPre, r.pre); proc.setParam (PID::revEL, r.el); proc.setParam (PID::revSize, r.size);
        proc.setParam (PID::revDamp, r.damp); proc.setParam (PID::revMix, r.mix);
        fxName[0] = r.name;
    }
    else
    {
        const auto& d = kDelayPresets[juce::jlimit (0, (int) (sizeof (kDelayPresets) / sizeof (kDelayPresets[0])) - 1, i)];
        proc.setParam (PID::dlySync, (float) d.sync); proc.setParam (PID::dlyTime, d.time);
        proc.setParam (PID::dlyFb, d.fb); proc.setParam (PID::dlyMix, d.mix);
        fxName[1] = d.name;
    }
    setFxTab (fxTab);
}

void PsychedelicEditor::showFxPresetMenu()
{
    juce::PopupMenu m;
    const int tab = fxTab;
    if (tab == 0) for (int i = 0; i < (int) (sizeof (kReverbPresets) / sizeof (kReverbPresets[0])); ++i) m.addItem (i + 1, kReverbPresets[i].name, true, fxName[0] == kReverbPresets[i].name);
    else          for (int i = 0; i < (int) (sizeof (kDelayPresets)  / sizeof (kDelayPresets[0]));  ++i) m.addItem (i + 1, kDelayPresets[i].name,  true, fxName[1] == kDelayPresets[i].name);
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (fxPreset).withMinimumWidth (fxPreset.getWidth()),
                     [safe, tab] (int r) { if (safe.getComponent() != nullptr && r > 0) safe->applyFxPreset (tab, r - 1); });
}

void PsychedelicEditor::showFxEditMenu()
{
    juce::PopupMenu m;
    m.addItem (1, fxTab == 0 ? "Reset reverb to Init" : "Reset delay to Init");
    if (fxTab == 0)
    {
        m.addSeparator();
        m.addSectionHeader ("TAIL TONE");
        m.addItem (2, "Bright tail");  m.addItem (3, "Medium tail");  m.addItem (4, "Dark tail");
    }
    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (fxEdit), [safe] (int r)
    {
        if (safe.getComponent() == nullptr || r <= 0) return;
        if (r == 1) safe->applyFxPreset (safe->fxTab, 0);
        else safe->proc.setParam (PID::revDamp, r == 2 ? 0.2f : (r == 3 ? 0.5f : 0.85f));
    });
}

void PsychedelicEditor::shiftKeys (int semis)
{
    keyLow = juce::jlimit (12, 60, keyLow + semis);
    keyboard.setLowestVisibleKey (keyLow);
    octLabel.setText (juce::MidiMessage::getMidiNoteName (keyLow, true, true, 3), juce::dontSendNotification);
}

// ---------------------------------------------------------------------------------------------------
void PsychedelicEditor::audition()
{
    if (proc.autoAudition.load()) proc.startAudition();
}

void PsychedelicEditor::tool (PsychedelicProcessor::PatternTool t)
{
    proc.applyPatternTool (t);
    audition();
}

// SPACE = start / stop the pattern audition (when the plugin window has keyboard focus)
bool PsychedelicEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey)
    {
        proc.previewOn.store (! proc.previewOn.load());
        return true;
    }
    return false;
}

void PsychedelicEditor::timerCallback()
{
    phase += 0.09f;
    const float lvl = juce::jlimit (0.0f, 1.0f, proc.outputLevel.load (std::memory_order_relaxed) * 2.0f);
    logo.setPulse (lvl);

    const int count = proc.midiActivity.load (std::memory_order_relaxed);
    if (count != lastMidiCount) { lastMidiCount = count; midiFlash = 1.0f; }
    midiFlash = std::max (0.0f, midiFlash - 0.12f);
    midiLed.setLevel (midiFlash);

    const bool previewing = proc.previewOn.load();                 // keep the button right if state changed elsewhere
    if (playBtn.getToggleState() != previewing)
    {
        playBtn.setToggleState (previewing, juce::dontSendNotification);
        playBtn.setButtonText (previewing ? "STOP" : "PLAY PATTERN");
    }

    // switches that can also change from a preset / automation: keep the lights and the dimming right
    const bool eq = parOn (PID::eqOn), lim = parOn (PID::limOn), dist = parOn (PID::distOn);
    if (eq != lastEq || lim != lastLim || dist != lastDist)
    {
        lastEq = eq; lastLim = lim; lastDist = dist;
        tpEq.repaint(); secDist.repaint();
        for (auto* k : { &eqLow, &eqMid, &eqHigh }) k->setAlpha (eq ? 1.0f : 0.45f);
        for (auto* k : { &limThresh, &limRel })      k->setAlpha (lim ? 1.0f : 0.45f);
    }

    if (flashLevel > 0.0f)                                        // the nav buttons make a panel glow briefly
    {
        flashLevel = std::max (0.0f, flashLevel - 0.045f);
        if (flashSec != nullptr) flashSec->setFlash (flashLevel);
        if (flashLevel <= 0.0f) flashSec = nullptr;
    }
    content.repaint (titleArea);
}


void PsychedelicEditor::paintContent (juce::Graphics& g)
{
    using namespace psycol;
    const int W = kBaseW, H = kBaseH;

    // deep-space backdrop
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b1533), 0.0f, 0.0f, bg, 0.0f, (float) H, false));
    g.fillAll();

    juce::Random stars (2112);                                       // fixed seed: stars never jump around
    for (int i = 0; i < 140; ++i)
    {
        const float x = stars.nextFloat() * (float) W, y = stars.nextFloat() * (float) H;
        const float a = 0.10f + 0.45f * stars.nextFloat(), sz = 0.8f + 1.4f * stars.nextFloat();
        g.setColour (juce::Colours::white.withAlpha (a));
        g.fillEllipse (x, y, sz, sz);
    }

    g.setGradientFill (juce::ColourGradient (blue.withAlpha (0.18f), (float) W * 0.12f, 20.0f,
                                             juce::Colours::transparentBlack, (float) W * 0.12f, 210.0f, true));
    g.fillRect (0, 0, W, 220);

    // depth: soft shadow under every panel so they sit above the background
    juce::DropShadow shadow (juce::Colours::black.withAlpha (0.75f), 14, { 0, 6 });
    for (auto* s : allSections) shadow.drawForRectangle (g, s->getBounds());

    // title: silver lettering with a pulsing blue glow
    const float lvl   = juce::jlimit (0.0f, 1.0f, proc.outputLevel.load (std::memory_order_relaxed) * 2.0f);
    const float pulse = 0.55f + 0.25f * std::sin (phase) + 0.35f * lvl;
    auto t = titleArea.toFloat();
    g.setFont (PsyLookAndFeel::mono (34.0f, true));
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (blue.withAlpha (0.07f * (float) i * pulse));
        g.drawText ("PSYCHEDELIC", t.expanded ((float) i * 0.8f), juce::Justification::centredLeft);
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));              // 3D: dark extrusion under the lettering
    g.drawText ("PSYCHEDELIC", t.translated (1.5f, 2.5f), juce::Justification::centredLeft);
    g.setColour (silverHi.interpolatedWith (blue, 0.35f * lvl));
    g.drawText ("PSYCHEDELIC", t, juce::Justification::centredLeft);

    g.setColour (dim);
    g.setFont (PsyLookAndFeel::mono (10.5f, true));
    g.drawText ("ACID LINE SYNTHESIZER", titleArea.withTrimmedTop (titleArea.getHeight() - 14).toFloat(), juce::Justification::centredLeft);
}


void PsychedelicEditor::layoutContent()
{
    // The reference picture is 1536 x 1024; D() converts its coordinates to this 1440 x 1000 canvas.
    auto D = [] (float x1, float y1, float x2, float y2)
    {
        const float fx = (float) kBaseW / 1536.0f, fy = (float) kBaseH / 1024.0f;
        return juce::Rectangle<int> (juce::roundToInt (x1 * fx), juce::roundToInt (y1 * fy), juce::roundToInt ((x2 - x1) * fx), juce::roundToInt ((y2 - y1) * fy));
    };

    // ---- header: logo | title | preset bar | scope -------------------------------------------------
    auto r = content.getLocalBounds().reduced (14, 4);
    auto h = r.removeFromTop (70);
    logo.setBounds (h.removeFromLeft (74).reduced (2));
    h.removeFromLeft (8);
    titleArea = h.removeFromLeft (360);
    scope.setBounds (h.removeFromRight (230).reduced (0, 6));
    h.removeFromRight (12);
    auto bar = h.withSizeKeepingCentre (h.getWidth(), 30);
    prevBtn.setBounds (bar.removeFromLeft (32));      bar.removeFromLeft (4);
    settingsBtn.setBounds (bar.removeFromRight (92)); bar.removeFromRight (4);
    saveBtn.setBounds (bar.removeFromRight (60));     bar.removeFromRight (8);
    abB.setBounds (bar.removeFromRight (30));         bar.removeFromRight (2);
    abA.setBounds (bar.removeFromRight (30));         bar.removeFromRight (8);
    nextBtn.setBounds (bar.removeFromRight (32));     bar.removeFromRight (4);
    presetBtn.setBounds (bar);

    // ---- panels ------------------------------------------------------------------------------------
    secNav.setBounds    (D (6, 82, 134, 240));
    secOsc.setBounds    (D (140, 82, 396, 240));
    secFilter.setBounds (D (402, 82, 794, 240));
    secEnv.setBounds    (D (800, 82, 1532, 240));
    secMode.setBounds   (D (4, 250, 282, 490));
    tpFx.setBounds      (D (290, 250, 738, 490));
    tpEq.setBounds      (D (746, 250, 1178, 490));
    secDist.setBounds   (D (1186, 250, 1532, 490));
    secSeq.setBounds    (D (6, 497, 1530, 860));
    secKeys.setBounds   (D (4, 880, 1532, 1006));

    // navigation buttons
    {
        auto n = secNav.getLocalBounds().reduced (8, 8);
        const int bh = (n.getHeight() - 3 * 5) / 4;
        for (auto* b : { &navOsc, &navFilter, &navEnv, &navSeq }) { b->setBounds (n.removeFromTop (bh)); n.removeFromTop (5); }
    }
    playMode.setBounds (secMode.getLocalBounds().reduced (6, 4));

    // distortion: model drop-down on top, four knobs underneath
    {
        auto a = secDist.getLocalBounds().withTrimmedTop (30).reduced (8, 2);
        distModel.setBounds (a.removeFromTop (52));
        a.removeFromTop (4);
        const int w = a.getWidth() / 4;
        for (auto* k : { &drive, &distLowCut, &distTone, &distMix }) k->setBounds (a.removeFromLeft (w));
    }

    // reverb | delay: preset row, then four knobs
    {
        auto a = tpFx.contentArea();
        auto row = a.removeFromTop (34).reduced (2, 0);
        fxFolder.setBounds (row.removeFromLeft (46).withSizeKeepingCentre (46, 30));  row.removeFromLeft (8);
        fxEdit.setBounds (row.removeFromRight (86).withSizeKeepingCentre (86, 30));    row.removeFromRight (8);
        fxPreset.setBounds (row.withSizeKeepingCentre (row.getWidth(), 30));
        a.removeFromTop (6);
        const int w = a.getWidth() / 4;
        for (juce::Component* c : std::initializer_list<juce::Component*> { &revPre, &revEL, &revSize, &revMix }) c->setBounds (a.withWidth (w).withX (a.getX() + w * (int) (c == &revEL ? 1 : c == &revSize ? 2 : c == &revMix ? 3 : 0)));
        for (juce::Component* c : std::initializer_list<juce::Component*> { &dlySync, &dlyTime, &dlyFb, &dlyMix }) c->setBounds (a.withWidth (w).withX (a.getX() + w * (int) (c == &dlyTime ? 1 : c == &dlyFb ? 2 : c == &dlyMix ? 3 : 0)));
    }

    // eq | limiter: three eq knobs, a divider, two limiter knobs (both groups always visible)
    {
        auto a = tpEq.getLocalBounds().withTrimmedTop (46).withTrimmedBottom (6).reduced (10, 0);
        const int w = a.getWidth() / 5;
        eqLow.setBounds (a.getX(), a.getY(), w, a.getHeight());                         eqMid.setBounds (a.getX() + w, a.getY(), w, a.getHeight());
        eqHigh.setBounds (a.getX() + 2 * w, a.getY(), w, a.getHeight());
        limThresh.setBounds (a.getX() + 3 * w + 6, a.getY(), w, a.getHeight());         limRel.setBounds (a.getX() + 4 * w + 6, a.getY(), w - 6, a.getHeight());
    }

    // ---- sequencer panel: pattern bar, transport row, pattern editor ----------------------------------
    {
        auto inner = secSeq.getBounds().reduced (10, 6);
        auto bar2 = inner.removeFromTop (38);
        inner.removeFromTop (6);
        const int gap = 8;
        seqTab.setBounds (bar2.removeFromLeft (176));                   bar2.removeFromLeft (gap + 12);
        auto right = bar2.removeFromRight (46 * 3 + 104 + 140 + gap * 4);
        patPrev.setBounds (bar2.removeFromLeft (38));                   bar2.removeFromLeft (6);
        patNext.setBounds (bar2.removeFromRight (38));                  bar2.removeFromRight (6);
        patName.setBounds (bar2);
        heartBtn.setBounds (right.removeFromLeft (46));                 right.removeFromLeft (gap);
        copyBtn.setBounds (right.removeFromLeft (46));                  right.removeFromLeft (gap);
        shuffleBtn.setBounds (right.removeFromLeft (46));               right.removeFromLeft (gap);
        editBtn.setBounds (right.removeFromLeft (104));                 right.removeFromLeft (gap);
        randBtn.setBounds (right);

        auto tr = inner.removeFromTop (40);
        inner.removeFromTop (6);
        struct Slot { juce::Component* c; float w; int hh; };
        const std::initializer_list<Slot> slots = { { &playBtn, 1.5f, 28 }, { &autoBtn, 1.1f, 28 }, { &syncBtn, 1.1f, 28 }, { &tempo, 1.5f, 0 }, { &seqLen, 1.2f, 0 },
                                                    { &swing, 1.2f, 0 }, { &gate, 1.2f, 0 }, { &transpose, 1.4f, 0 }, { &midiPad, 1.6f, 30 }, { &saveMidiBtn, 1.1f, 28 }, { &midiLed, 0.5f, 26 } };
        float tot = 0; for (auto& s : slots) tot += s.w;
        float x = (float) tr.getX();
        for (auto& s : slots)
        {
            const int w = juce::roundToInt ((float) tr.getWidth() * s.w / tot);
            juce::Rectangle<int> b ((int) x, tr.getY(), w, tr.getHeight());
            s.c->setBounds (s.hh > 0 ? b.withSizeKeepingCentre (b.getWidth() - 6, s.hh) : b.reduced (3, 0));
            x += (float) w;
        }
        patternEditor.setBounds (inner.withTrimmedBottom (2));
    }

    // ---- keyboard panel ------------------------------------------------------------------------------------
    {
        auto k = secKeys.getBounds().reduced (10, 8);
        keysBtn.setBounds (k.removeFromLeft (112).withSizeKeepingCentre (112, 64));   k.removeFromLeft (8);
        auto oc = k.removeFromLeft (52);
        octUpBtn.setBounds (oc.removeFromTop (34));
        octLabel.setBounds (oc.removeFromTop (oc.getHeight() - 34));
        octDnBtn.setBounds (oc);
        k.removeFromLeft (8);
        keyboard.setKeyWidth ((float) k.getWidth() / 35.0f);
        keyboard.setBounds (k);
    }
}

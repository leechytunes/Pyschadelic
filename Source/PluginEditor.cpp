#include "PluginEditor.h"

PsychedelicEditor::PsychedelicEditor (PsychedelicProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      wave (p.apvts, PID::wave, "WAVE"), tune (p.apvts, PID::tune, "TUNE"), sub (p.apvts, PID::sub, "SUB"),
      cutoff (p.apvts, PID::cutoff, "CUTOFF"), res (p.apvts, PID::res, "RESO"), filterDisplay (p.apvts),
      envmod (p.apvts, PID::envmod, "ENV MOD"), decay (p.apvts, PID::decay, "DECAY"),
      accent (p.apvts, PID::accent, "ACCENT"), slide (p.apvts, PID::slide, "SLIDE"),
      distModel (p.apvts, PID::driveMode, "MODEL"), drive (p.apvts, PID::drive, "DRIVE"),
      distTone (p.apvts, PID::distTone, "TONE"), distMix (p.apvts, PID::distMix, "MIX"), distLowCut (p.apvts, PID::distLowCut, "LOW CUT"),
      eqLow (p.apvts, PID::eqLow, "LOW"), eqMid (p.apvts, PID::eqMid, "MID"),
      eqMidHz (p.apvts, PID::eqMidHz, "MID HZ"), eqHigh (p.apvts, PID::eqHigh, "HIGH"),
      chRate (p.apvts, PID::chRate, "RATE"), chDepth (p.apvts, PID::chDepth, "DEPTH"), chMix (p.apvts, PID::chMix, "MIX"),
      lfoShape (p.apvts, PID::lfoShape, "SHAPE"), lfoSync (p.apvts, PID::lfo1Sync, "SYNC"), lfoTarget (p.apvts, PID::lfoTarget, "TARGET"),
      lfoRate (p.apvts, PID::lfoRate, "RATE"), lfoDepth (p.apvts, PID::lfoDepth, "DEPTH"),
      playMode (p.apvts, PID::playMode, "PLAY MODE"), arpMode (p.apvts, PID::arpMode, "MODE"), arpRate (p.apvts, PID::arpRate, "RATE"),
      arpOct (p.apvts, PID::arpOct, "OCTAVES"), arpGate (p.apvts, PID::arpGate, "GATE"),
      arpAccent (p.apvts, PID::arpAccent, "ACCENT"), arpSlide (p.apvts, PID::arpSlide, "SLIDE"), arpLatch (p.apvts, PID::arpLatch, "LATCH"),
      dlySync (p.apvts, PID::dlySync, "SYNC"), dlyTime (p.apvts, PID::dlyTime, "TIME"),
      dlyFb (p.apvts, PID::dlyFb, "FEEDBACK"), dlyMix (p.apvts, PID::dlyMix, "MIX"),
      revSize (p.apvts, PID::revSize, "SIZE"), revDamp (p.apvts, PID::revDamp, "DAMP"), revMix (p.apvts, PID::revMix, "MIX"),
      level (p.apvts, PID::level, "LEVEL"), limOn (p.apvts, PID::limOn, "LIMITER"),
      limGain (p.apvts, PID::limGain, "PUSH"), limCeil (p.apvts, PID::limCeil, "CEILING"),
      tempo (p.apvts, PID::tempo, "TEMPO"), seqLen (p.apvts, PID::seqLen, "LENGTH"), swing (p.apvts, PID::swing, "SWING"),
      gate (p.apvts, PID::gate, "GATE"), transpose (p.apvts, PID::transpose, "TRANSPOSE"),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      patternEditor (p), midiPad (p), scope (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);
    content.onPaint = [this] (juce::Graphics& g) { paintContent (g); };

    // ---- panels --------------------------------------------------------------------------------
    secOsc.addChild (wave); secOsc.addChild (tune); secOsc.addChild (sub);
    secFilter.addChild (cutoff); secFilter.addChild (res);
    secView.addChild (filterDisplay);  secMode.addChild (playMode);
    secEnv.addChild (envmod); secEnv.addChild (decay); secEnv.addChild (accent); secEnv.addChild (slide);
    secDist.addChild (distModel, 1.5f); secDist.addChild (drive); secDist.addChild (distLowCut); secDist.addChild (distTone); secDist.addChild (distMix);
    secEq.addChild (eqLow); secEq.addChild (eqMid); secEq.addChild (eqMidHz); secEq.addChild (eqHigh);
    secChorus.addChild (chRate); secChorus.addChild (chDepth); secChorus.addChild (chMix);
    secDelay.addChild (dlySync, 1.3f); secDelay.addChild (dlyTime); secDelay.addChild (dlyFb); secDelay.addChild (dlyMix);
    secReverb.addChild (revSize); secReverb.addChild (revDamp); secReverb.addChild (revMix);
    secOut.addChild (level); secOut.addChild (limOn, 1.1f); secOut.addChild (limGain); secOut.addChild (limCeil);

    allSections = { &secOsc, &secFilter, &secEnv, &secDist, &secEq, &secChorus, &secDelay, &secReverb, &secOut, &secLfo, &secArp, &secMode, &secView, &secSeq };
    for (auto* s : allSections) content.addAndMakeVisible (s);

    secLfo.addChild (lfoShape, 1.1f); secLfo.addChild (lfoSync, 1.1f); secLfo.addChild (lfoRate); secLfo.addChild (lfoTarget, 1.2f); secLfo.addChild (lfoDepth);
    secArp.addChild (arpMode, 1.4f); secArp.addChild (arpRate, 1.1f); secArp.addChild (arpOct);
    secArp.addChild (arpGate); secArp.addChild (arpAccent, 1.4f); secArp.addChild (arpSlide, 1.4f); secArp.addChild (arpLatch, 1.0f);

    for (auto* l : { &toolsLabel, &keysLabel })
    {
        l->setJustificationType (juce::Justification::centredLeft);
        l->setFont (PsyLookAndFeel::mono (11.0f, true));
        l->setColour (juce::Label::textColourId, psycol::dim);
        l->setInterceptsMouseClicks (false, false);
        content.addAndMakeVisible (l);
    }

    // ---- sequencer toolbar ---------------------------------------------------------------------
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &playBtn, &tempo, &seqLen, &swing, &gate, &transpose, &stepBtn, &pianoBtn, &clearBtn,
             &rndBtn, &rndSound, &rndPattern, &rndBoth, &midiPad, &saveMidiBtn, &midiLed, &patternEditor, &autoBtn, &syncBtn,
             &rotL, &rotR, &octDn, &octUp, &semiDn, &semiUp, &revBtn, &invBtn, &dblBtn, &halfBtn, &mutBtn, &copyBtn, &pasteBtn, &undoBtn, &keyboard })
        content.addAndMakeVisible (c);

    // AUTO-PLAY: choosing a preset / pressing RANDOMISE / using a pattern tool starts the audition by itself
    autoBtn.setClickingTogglesState (true);
    autoBtn.setToggleState (proc.autoAudition.load(), juce::dontSendNotification);
    autoBtn.onClick = [this] { proc.setAutoAudition (autoBtn.getToggleState()); };

    // HOST BPM: on = follow the project tempo (Ableton), off = the TEMPO slider sets the speed
    syncBtn.setClickingTogglesState (true);
    syncBtn.setTooltip ("ON: the pattern follows your DAW's tempo. OFF: the TEMPO slider sets the speed.");
    syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, PID::tempoSync, syncBtn);

    rotL.onClick   = [this] { tool (PsychedelicProcessor::PatternTool::RotateLeft); };
    rotR.onClick   = [this] { tool (PsychedelicProcessor::PatternTool::RotateRight); };
    octDn.onClick  = [this] { tool (PsychedelicProcessor::PatternTool::OctaveDown); };
    octUp.onClick  = [this] { tool (PsychedelicProcessor::PatternTool::OctaveUp); };
    semiDn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::SemiDown); };
    semiUp.onClick = [this] { tool (PsychedelicProcessor::PatternTool::SemiUp); };
    revBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Reverse); };
    invBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Invert); };
    dblBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Double); };
    halfBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Halve); };
    mutBtn.onClick = [this] { tool (PsychedelicProcessor::PatternTool::Mutate); };
    copyBtn.onClick  = [this] { proc.copyPattern(); };
    pasteBtn.onClick = [this] { proc.pastePattern(); audition(); };
    undoBtn.onClick  = [this] { proc.undoPattern(); };

    // on-screen test keys: click low on a key for an accent (velocity >= 110)
    keyboard.setAvailableRange (24, 84);
    keyboard.setLowestVisibleKey (36);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setVelocity (0.85f, true);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, psycol::silverHi);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, psycol::panelDeep);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, psycol::blue.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, psycol::blue.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, psycol::silverEdge);
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, psycol::ink);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.4f));
    setWantsKeyboardFocus (true);

    // PLAY PATTERN = the only way to start the internal sequencer (Ableton's play button does NOT)
    playBtn.setClickingTogglesState (true);
    playBtn.onClick = [this]
    {
        proc.previewOn.store (playBtn.getToggleState());
        playBtn.setButtonText (playBtn.getToggleState() ? "STOP" : "PLAY PATTERN");
    };

    stepBtn.setClickingTogglesState (true);  pianoBtn.setClickingTogglesState (true);
    stepBtn.setRadioGroupId (1);             pianoBtn.setRadioGroupId (1);
    stepBtn.setToggleState (true, juce::dontSendNotification);
    stepBtn.onClick  = [this] { patternEditor.setView (PatternEditor::View::Step); };
    pianoBtn.onClick = [this] { patternEditor.setView (PatternEditor::View::Piano); };
    clearBtn.onClick = [this] { proc.pushUndo(); proc.pattern.clear(); };

    // RANDOMISE with three modes
    for (auto* b : { &rndSound, &rndPattern, &rndBoth })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (2);
    }
    rndBoth.setToggleState (true, juce::dontSendNotification);
    rndBtn.onClick = [this]
    {
        const auto mode = rndSound.getToggleState()   ? psy::RandomMode::Sound
                        : rndPattern.getToggleState() ? psy::RandomMode::Pattern
                                                      : psy::RandomMode::Both;
        proc.randomise (mode);
        audition();
        presetBtn.setButtonText ("RANDOM " + juce::String (mode == psy::RandomMode::Sound ? "SOUND"
                                                         : mode == psy::RandomMode::Pattern ? "PATTERN" : "SOUND + PATTERN"));
        currentPreset = -1;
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

    // ---- header ------------------------------------------------------------------------------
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
    wave.setTip ("Oscillator shape. Saw is bright and buzzy (classic acid). Square is hollow and woody.");
    tune.setTip ("Fine tune the whole sound up or down in semitones.");
    sub.setTip ("Adds a deep note one octave below for extra weight.");
    cutoff.setTip ("How open the filter is. Low = dark and muffled, high = bright. This is the main acid knob.");
    res.setTip ("Resonance: the squelchy whistle at the filter cutoff. Turn it up for the classic 303 'wow'.");
    envmod.setTip ("How far each note sweeps the filter open. More = more squelch on every note.");
    decay.setTip ("How quickly the filter closes again after each note. Short = tight and plucky, long = open and sweeping.");
    accent.setTip ("How hard accented notes hit (louder, brighter, snappier). Accents are the starred steps in your pattern.");
    slide.setTip ("Glide time between notes that are linked with a slide. 303s use about 60 ms.");
    distModel.setTip ("Pick the distortion flavour. Soft ones add warmth, harder ones add grit and bite.");
    drive.setTip ("How hard the sound is pushed into the distortion.");
    distTone.setTip ("Darkens or brightens the distortion. Turn down if it sounds harsh.");
    distMix.setTip ("Blend between the clean sound and the distorted sound.");
    eqLow.setTip ("Boost or cut the low end.");     eqMid.setTip ("Boost or cut the middle range chosen by MID HZ.");
    eqMidHz.setTip ("Which middle frequency the MID knob affects.");  eqHigh.setTip ("Boost or cut the top end.");
    chRate.setTip ("Chorus speed.");  chDepth.setTip ("Chorus depth.");  chMix.setTip ("How much chorus you hear. Zero = off.");
    lfoShape.setTip ("The shape of the slow wobble (LFO).");  lfoSync.setTip ("Free = speed set by RATE. Other settings lock the wobble to your DAW's tempo.");
    lfoRate.setTip ("How fast the wobble moves (when SYNC is Free).");  lfoTarget.setTip ("What the wobble moves: filter cutoff, resonance or pitch.");
    lfoDepth.setTip ("How strongly the wobble affects its target. Zero = off.");
    playMode.setTip ("PLAY MODE. EXT: keys and MIDI clips play notes normally. SEQ: hold a key to play the pattern at that pitch (C2 = as written). ARP: hold a chord and it is arpeggiated. Click EXT, SEQ or ARP.");
    distLowCut.setTip ("Trims the bass before the distortion so the overdrive bites and stays tight. Zero (far left) = off.");
    arpMode.setTip ("Order the arpeggiator plays the held notes in.");  arpRate.setTip ("Speed of the arpeggiator.");
    arpOct.setTip ("How many octaves the arpeggio climbs.");  arpGate.setTip ("How long each arp note is held.");
    arpAccent.setTip ("When the arpeggiator adds accents.");  arpSlide.setTip ("When the arpeggiator slides between notes.");
    arpLatch.setTip ("Keeps the arpeggio playing after you let go of the keys.");
    dlySync.setTip ("Free = use TIME. Other settings lock the echoes to your DAW's tempo.");  dlyTime.setTip ("Echo time (when SYNC is Free).");
    dlyFb.setTip ("How many times the echo repeats.");  dlyMix.setTip ("How much echo you hear. Zero = off.");
    revSize.setTip ("Size of the reverb room.");  revDamp.setTip ("Higher = darker, softer reverb tail.");  revMix.setTip ("How much reverb you hear. Zero = off.");
    level.setTip ("Overall volume of the plugin.");
    limOn.setTip ("Safety limiter. Keeps loud sounds from clipping. Leave on unless you have a reason.");
    limGain.setTip ("Pushes the sound louder into the limiter for a thicker, punchier level.");  limCeil.setTip ("The loudest level the plugin will output.");
    tempo.setTip ("Pattern speed. Only used when HOST BPM is off.");
    seqLen.setTip ("How many steps the pattern has before it loops (1 to 16).");
    swing.setTip ("Pushes every second step late for a shuffled, groovy feel.");
    gate.setTip ("How long each note rings before it is cut.");
    transpose.setTip ("Move the whole pattern up or down in semitones.");
    playBtn.setTooltip ("Hear the pattern inside the plugin. Press again (or the space bar) to stop. Your DAW's play button does not start this.");
    autoBtn.setTooltip ("ON: the pattern starts playing by itself whenever you pick a preset or press RANDOMISE.");
    stepBtn.setTooltip ("Edit the pattern as 16 steps: click to set notes, accents and slides.");
    pianoBtn.setTooltip ("Edit the pattern on a piano-roll grid.");
    clearBtn.setTooltip ("Empty the pattern (UNDO brings it back).");
    rndBtn.setTooltip ("Make something new. Use SOUND, PATTERN or BOTH to choose what changes.");
    rndSound.setTooltip ("RANDOMISE changes the sound only.");  rndPattern.setTooltip ("RANDOMISE changes the pattern only.");  rndBoth.setTooltip ("RANDOMISE changes the sound and the pattern.");
    midiPad.setTooltip ("Drag this onto a MIDI track in your DAW to drop the pattern in as a MIDI clip.");
    saveMidiBtn.setTooltip ("Save the pattern as a .mid file you can import anywhere.");
    undoBtn.setTooltip ("Undo the last pattern change.");  copyBtn.setTooltip ("Copy the pattern.");  pasteBtn.setTooltip ("Paste a copied pattern.");
    mutBtn.setTooltip ("Make small random changes to the pattern.");  revBtn.setTooltip ("Play the pattern backwards.");  invBtn.setTooltip ("Flip the melody upside down.");
    dblBtn.setTooltip ("Double the pattern length by repeating it.");  halfBtn.setTooltip ("Halve the pattern length.");
    presetBtn.setTooltip ("Choose from 120 factory sounds and your saved sounds.");
    prevBtn.setTooltip ("Previous preset.");  nextBtn.setTooltip ("Next preset.");
    saveBtn.setTooltip ("Save your current sound as a preset of your own.");
    settingsBtn.setTooltip ("Window size, auto-play and the quick-start guide.");
    abA.setTooltip ("Sound A. Switch between A and B to compare two versions of a sound.");
    abB.setTooltip ("Sound B. Switch between A and B to compare two versions of a sound.");
}

void PsychedelicEditor::showQuickStart()
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Welcome to Psychedelic",
        "1.  Pick a sound with the SELECT PRESET button (or the < > arrows). The pattern starts playing by itself.\n\n"
        "2.  Turn the CUTOFF and RESO knobs while it plays. That is the acid sound.\n\n"
        "3.  Click the steps in the pattern to change notes. A star is an accent, a tilde is a slide. RANDOMISE makes new ideas.\n\n"
        "4.  Happy with it? Drag the DRAG MIDI pad onto a MIDI track in your DAW.\n\n"
        "5.  To play the pattern from a MIDI keyboard, turn the PLAY MODE dial to SEQ and hold a key. EXT plays notes normally, ARP arpeggiates.\n\n"
        "Rest your mouse on any control for a hint. You can reopen this guide any time from SETTINGS.");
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
    m.addItem (3001, "Auto-play pattern when choosing a preset / randomising", true, proc.autoAudition.load());
    m.addItem (2001, "Open user preset folder...");
    m.addItem (4001, "Quick-start guide...");

    juce::Component::SafePointer<PsychedelicEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (settingsBtn),
                     [safe] (int result)
                     {
                         if (safe.getComponent() == nullptr || result <= 0) return;
                         if (result == 3001)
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
    undoBtn.setEnabled (proc.canUndo());
    pasteBtn.setEnabled (proc.canPaste());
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
    juce::DropShadow shadow (juce::Colours::black.withAlpha (0.65f), 12, { 0, 5 });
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

void PsychedelicEditor::layoutRow (juce::Rectangle<int> row, std::initializer_list<std::pair<Section*, float>> parts)
{
    float total = 0.0f;
    for (auto& p : parts) total += p.second;
    const int gap = 8;
    const float unit = (float) (row.getWidth() - gap * ((int) parts.size() - 1)) / total;
    float x = (float) row.getX();
    for (auto& p : parts)
    {
        const int w = juce::roundToInt (unit * p.second);
        p.first->setBounds ((int) x, row.getY(), w, row.getHeight());
        x += unit * p.second + (float) gap;
    }
}

void PsychedelicEditor::layoutContent()
{
    auto r = content.getLocalBounds().reduced (14, 12);

    // ---- header: logo | title | preset bar | scope -------------------------------------------------
    auto h = r.removeFromTop (74);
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
    r.removeFromTop (8);

    // ---- rows of panels -----------------------------------------------------------------------------
    const int gap = 8;
    auto row1 = r.removeFromTop (140);  r.removeFromTop (gap);       // synth knobs + LFO
    auto row2 = r.removeFromTop (168);  r.removeFromTop (gap);       // play mode dial, arpeggiator, distortion, output
    auto row3 = r.removeFromTop (146);  r.removeFromTop (gap);       // filter display + effects
    layoutRow (row1, { { &secOsc, 3.0f }, { &secFilter, 2.0f }, { &secEnv, 4.0f }, { &secLfo, 5.4f } });
    layoutRow (row2, { { &secMode, 2.3f }, { &secArp, 7.1f }, { &secDist, 5.1f }, { &secOut, 4.0f } });
    layoutRow (row3, { { &secView, 3.6f }, { &secEq, 3.8f }, { &secChorus, 2.8f }, { &secDelay, 4.2f }, { &secReverb, 2.8f } });

    // ---- sequencer panel: pattern grid on the left, edit controls in the middle, big buttons on the right ----------------
    secSeq.setBounds (r);
    auto inner = r.withTrimmedTop (26).reduced (10, 4);
    auto right = inner.removeFromRight (212);   inner.removeFromRight (10);
    auto mid   = inner.removeFromRight (262);   inner.removeFromRight (10);

    // right column: COPY / PASTE / CLEAR, then PLAY, AUTO-PLAY / UNDO, the MIDI drag pad
    {
        auto top = right.removeFromTop (50);
        const int w3 = (top.getWidth() - 12) / 3;
        copyBtn.setBounds (top.removeFromLeft (w3));  top.removeFromLeft (6);
        pasteBtn.setBounds (top.removeFromLeft (w3)); top.removeFromLeft (6);
        clearBtn.setBounds (top);
        right.removeFromTop (8);
        playBtn.setBounds (right.removeFromTop (48));  right.removeFromTop (6);
        auto two = right.removeFromTop (30);
        autoBtn.setBounds (two.removeFromLeft (two.getWidth() / 2 - 3)); two.removeFromLeft (6);
        undoBtn.setBounds (two);
        right.removeFromTop (8);
        midiPad.setBounds (right.removeFromTop (52));  right.removeFromTop (6);
        saveMidiBtn.setBounds (right.removeFromTop (30));  right.removeFromTop (6);
        midiLed.setBounds (right.removeFromTop (26));
    }

    // middle column: TEMPO / LENGTH / SWING / GATE / TRANSPOSE (two across), RANDOMISE, STEP / PIANO
    {
        auto place2 = [] (juce::Rectangle<int> row, juce::Component& a, juce::Component& b)
        {
            const int w = row.getWidth() / 2;
            a.setBounds (row.removeFromLeft (w).reduced (3, 0));
            b.setBounds (row.reduced (3, 0));
        };
        auto r1 = mid.removeFromTop (40);
        tempo.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (3, 0));
        syncBtn.setBounds (r1.reduced (3, 0).withSizeKeepingCentre (r1.getWidth() - 6, 26).translated (0, 6));
        place2 (mid.removeFromTop (40), seqLen, swing);
        place2 (mid.removeFromTop (40), gate, transpose);
        mid.removeFromTop (8);
        rndBtn.setBounds (mid.removeFromTop (34));  mid.removeFromTop (4);
        auto rr = mid.removeFromTop (30);
        const int w3 = (rr.getWidth() - 8) / 3;
        rndSound.setBounds (rr.removeFromLeft (w3));   rr.removeFromLeft (4);
        rndPattern.setBounds (rr.removeFromLeft (w3)); rr.removeFromLeft (4);
        rndBoth.setBounds (rr);
        mid.removeFromTop (8);
        auto vv = mid.removeFromTop (30);
        stepBtn.setBounds (vv.removeFromLeft (vv.getWidth() / 2 - 2)); vv.removeFromLeft (4);
        pianoBtn.setBounds (vv);
    }

    // left column: pattern editor, pattern tools strip, test keyboard
    struct Slot { juce::Component* c; float w; };
    auto placeRow = [] (juce::Rectangle<int> area, std::initializer_list<Slot> slots)
    {
        float total = 0.0f;
        for (auto& s : slots) total += s.w;
        const float unit = (float) area.getWidth() / total;
        float x = (float) area.getX();
        for (auto& s : slots)
        {
            const int w = juce::roundToInt (unit * s.w);
            juce::Rectangle<int> b ((int) x, area.getY(), w, area.getHeight());
            s.c->setBounds (b.withSizeKeepingCentre (b.getWidth() - 4, 26));
            x += unit * s.w;
        }
    };
    {
        auto keys = inner.removeFromBottom (56);
        keysLabel.setBounds (keys.removeFromLeft (84));
        keyboard.setKeyWidth ((float) keys.getWidth() / 28.0f);        // about 28 white keys visible in the narrower column
        keyboard.setBounds (keys);
        inner.removeFromBottom (4);
        auto strip = inner.removeFromBottom (30);
        toolsLabel.setBounds (strip.removeFromLeft (84));
        placeRow (strip, { { &rotL, 0.9f }, { &rotR, 0.9f }, { &octDn, 0.9f }, { &octUp, 0.9f }, { &semiDn, 0.9f }, { &semiUp, 0.9f },
                           { &revBtn, 1.2f }, { &invBtn, 1.1f }, { &dblBtn, 0.7f }, { &halfBtn, 0.7f }, { &mutBtn, 1.2f } });
        inner.removeFromBottom (4);
    }
    patternEditor.setBounds (inner);
}

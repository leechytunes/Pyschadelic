# PSYCHEDELIC  v3

An original acid-bassline synthesizer plugin (VST3 / AU / Standalone) in brushed silver, black and space blue.
Inspired by the *style* of TB-303 instruments - no code, artwork or branding from any other product.

## Build (macOS: Terminal + CMake)

    cd Psychedelic
    cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
    cmake --build build --config Release -j 8
    open build/Psychedelic_artefacts/Release/Standalone/Psychedelic.app

JUCE 8.0.4 is downloaded automatically. The VST3 / AU is copied to your plug-in folders after the build.

## How playback works in a DAW (Ableton)

* **MIDI notes always play the synth** - a MIDI clip on the track, a keyboard, or the DRAG MIDI file.
  Velocity 110+ = accent, overlapping notes = slide, mod wheel = vibrato, pitch bend = +-2 semitones.
* **Pressing play in Ableton does NOT start the built-in sequencer.** With no MIDI clip it stays silent.
* **PLAY PATTERN** (in the sequencer panel) is the only thing that starts the internal pattern. While it runs and
  the host is rolling it locks to the host's beat grid. Held MIDI notes take priority over it.
* **AUDITION before you export**: PLAY PATTERN (or the SPACE bar) plays the pattern with the current sound right inside the plugin,
  at your project tempo, so what you hear is what DRAG MIDI gives you. **AUTO-PLAY** starts it for you whenever you pick a preset,
  press RANDOMISE or use a pattern tool (switch it off in SETTINGS or with the AUTO-PLAY button). The **TEST KEYS** along the
  bottom play the sound with no MIDI track needed (click low on a key for an accent).
* **DRAG MIDI** / **SAVE .MID** export the current pattern as a MIDI clip. The **MIDI IN** light blinks when notes arrive.

## Sound

* Filter: zero-delay-feedback 4-pole ladder, cutoff 12 Hz - 18 kHz, self-oscillation tracks the cutoff knob.
* DISTORTION: 20 models (Soft Tube, Warm Tape, Smooth Sat, Arctan, Hard Clip, Cubic Clip, Diode, Overdrive, Fuzz Bias,
  Big Fuzz, Triode, Sine Shaper, Sine Fold, Triangle Fold, Soft Fold, Half Rect, Full Rect, Chebyshev, Bit Crush,
  Industrial) with Drive, Tone and Mix. All models are level-matched.
* FX chain: 3-band EQ -> chorus -> ping-pong delay (free or tempo synced) -> reverb -> look-ahead limiter.

## New in v3

* **Pattern tools** (under the sequencer): rotate left / right, octave and semitone up / down, reverse, invert, x2 / /2 length,
  MUTATE (a few small random changes), COPY / PASTE and **UNDO** (also undoes step edits, RANDOMISE and preset loads).
* **Modulation engine** (behind the scenes): a second LFO and a six-slot matrix (Accent / LFO 2 / Env Follow / Note Random ... -> Cutoff,
  Drive, Reverb Mix ...) are built into the sound engine. 15 factory presets and RANDOMISE use it. It has no panel on screen to keep the
  window uncluttered - the LFO panel still has LFO 1.
* **Arpeggiator**: hold a chord (or let Ableton play one from a clip) and it plays the notes one by one. Modes Up, Down, Up-Down,
  As Played, Random, Bounce; rates 1/4 .. 1/32 incl. triplets; 1-4 octaves; gate; accent (velocity / every 4th / cycle start);
  slide (every 2nd / all); LATCH. It locks to Ableton's beat grid while the host plays, and holds no stuck notes when you press stop.
* **Dark Acid** folder: 20 new presets (hard driving 303s, rave stabs and screamers, rumbling acid bass, industrial) at 148-160 BPM.
* **A / B compare** buttons next to SAVE, knobs that glow as they move, a brighter play-head, and click-free preset changes.
* The window now opens at the biggest size that fits your screen (until you choose a size in SETTINGS).

## Presets

120 factory presets in six folders of 20: Classic 303, Squelch Leads, Warehouse, Hypnotic, Rolling Bass, Dark Acid.
SAVE stores your own presets in `Documents/Psychedelic/User Presets` (shown as the USER folder in the preset menu).

## RANDOMISE

SOUND / PATTERN / BOTH. Every random sound is rendered offline and checked (not silent, no clipping, no harsh fizz) and
repaired before you hear it.

## SETTINGS

GUI size 100 / 75 / 50 / 25 %, and a shortcut to the user preset folder.

## Sharing it (one-click installer + website)

    sh Tools/make_installer.sh

Builds a Mac installer (`Psychedelic-Installer.pkg`, works on Apple Silicon and Intel) on your Desktop. `website/index.html` is a ready-made
download page: put your download link in the button and host the folder anywhere (GitHub Pages, Netlify ...).

## Mac AND Windows downloads (automatic)

`.github/workflows/build-installers.yml` makes GitHub build both installers for you (`Psychedelic-Mac-Installer.zip`,
`Psychedelic-Windows-Installer.exe`) every time you publish a Release. The Windows installer is described in
`Tools/installer/windows/Psychedelic.iss`. Put your GitHub name into `website/index.html` and host that page anywhere.

## Tests (no JUCE needed)

    sh Tests/run_all.sh

Layout: `Source/DSP` pure C++ engine, `Source/UI` look and widgets, `Tools/gen_presets3.py` regenerates the preset table.


## Playing the pattern from a MIDI keyboard
Turn the **PLAY MODE** dial (the big dial at the left, under the OSC buttons) to **SEQ**. Hold a key and the pattern plays, transposed to that key (C2 plays it as written); let go and it stops. **EXT** (the default) makes keys and MIDI clips play notes as normal, and **ARP** turns held notes into an arpeggio.

## Tempo
By default the pattern follows your DAW's project tempo (**HOST BPM** on). Turn HOST BPM off and the **TEMPO** slider sets the speed instead, even inside a DAW.

## Built for beginners
Every knob and button has a plain-English hover hint (rest the mouse on it). A quick-start card appears the first time the plugin opens, and SETTINGS has a Quick-start guide item to show it again.

## Layout
The window follows the reference design: preset bar on top; row one has the OSC / FILTER / ENV / SEQ buttons (click one to make that panel glow), then OSCILLATOR, FILTER (with its response display) and ENVELOPE (now with ATTACK); row two has the big PLAY MODE dial (EXT / SEQ / ARP), the REVERB | DELAY panel (with effect presets), the EQ | LIMITER panel (each can be switched on or off) and DISTORTION (the light next to the title switches it on or off). Below is the sequencer: a pattern bar (browse the 120 patterns, favourite heart, copy / paste / undo / clear, shuffle, EDIT for pattern tools, RANDOM), the transport row (PLAY PATTERN, AUTO-PLAY, HOST BPM, TEMPO, LENGTH, SWING, GATE, TRANSPOSE, drag-to-DAW MIDI pad) and the pattern editor, with the test keyboard along the bottom.

Controls that are not on the main window (waveform, arpeggiator options, LFO, chorus, EQ mid frequency, output level, limiter ceiling and push) are still part of every preset. Open them from **SETTINGS > More sound settings**.

# Crazy Diamond Machine by R.J.

A multi-engine synth instrument (VST3, AU, Standalone). Two layer slots each run an engine with its own volume, pan and key range, so you can stack or split sounds. Engines:

- **Analog**: a virtual-analog subtractive synth with three models. **MINI** has 3 oscillators, a 24 dB ladder filter, mono/legato and glide. **ARP** has a brighter 4-pole filter, sync, PWM and a Pro Soloist aftertouch mode. **PROPHET** is 5-10 voice poly with poly-mod, unison and per-voice slop. All three share 2 LFOs, wheel, aftertouch and velocity routing, adjustable bend range, and an Age knob for analog drift.
- **EMS**: a VCS3 / Synthi AKS-style engine with 3 oscillators, noise, a ring modulator, a gritty 18 dB diode filter, a trapezoid envelope and a spring reverb. A pin matrix routes any source to any destination. It also has an automatable XY joystick (mappable to MIDI CCs) and a 16-step sequencer. The sequencer syncs to the host and can play the engine with no MIDI input. Turn on **Seq On**; **Seq Run** chooses Free, Host Play or Key Held, and with Key Transpose on, a played key transposes the pattern.
- **Tapes**: Mellotron M400 / MkII-style tape sounds made by synthesis: 3 Violins, Cello, Flute, MkII Flute, Male and Female Choir, 8 Choir, Brass and MkII Strings+Brass. Each key behaves like a tape: notes fade out after 8 seconds, with soft attacks and per-key wow and flutter, plus tape saturation and hiss. **Tape Condition** sets per-key tuning and level quirks, and **Speed** works like the tape speed knob (±2 semitones). Velocity is off by default. To play your own samples, click **Load Sample Folder...** on the Tapes page and set the source to **Your Samples**. The folder should hold one WAV per key, named by note (`C3`, `F#4`, `Db2`) or MIDI number (`Flute_060.wav`). The folder is saved with your project.
- **Combo Keys**: three keyboard models.
  - **LOWREY**: a 60s home organ with Harpsichord, Vibraharp, Guitar, Music Box and Flute stops you can layer, plus a strong organ vibrato. The defaults are a starting point for the "Lucy in the Sky with Diamonds" intro tone.
  - **SOLINA**: a string ensemble with Violin, Viola, Cello and Bass tabs (Bass sounds only below C3), slow Crescendo and Sustain, and the triple-BBD ensemble chorus.
  - **COMBO**: a 9-drawbar organ with single-trigger percussion and key click.

  LOWREY and SOLINA use a divide-down tone bank like the originals, so every octave is phase-locked and the vibrato moves all keys together.
- **Guitar**: a keyboard-played electric lead aimed at the "Shine On You Crazy Diamond" tone. A physically modelled string (Strat-style pickups, pick position, string damping, a touch of body resonance) runs through a compressor, light overdrive or fuzz, a clean-loud British valve amp, a 4x12 cabinet filter, tape echo and reverb. Two buttons on the Guitar page load the sub-presets: **Shine On** (compressed neck pickup, long echo, big reverb; also the default) and **Wish You Were Here** (cleaner and drier). See [Playing the Guitar engine](#playing-the-guitar-engine).
- **Rhythm Box**: a small CR-78-style drum machine. Kick, snare, rim, hi-hat, cowbell, conga, tambourine and guiro are all synthesized from resonators, square waves and filtered noise, with Level, Tune and Decay per voice. Play them from MIDI (36 kick, 37 rim, 38 snare, 42 hi-hat, 54 tambourine, 56 cowbell, 63 conga, 73 guiro) or run the 16-step pattern player. See [Using the Rhythm Box](#using-the-rhythm-box).
- **Sine Test**: a plain sine for checking signal flow.

## The interface

The window is one panel in a vintage style, drawn entirely as vector graphics: no images, no copied artwork.

- **Top bar:** the preset browser, the **A** and **B** layer selectors, **Master** volume, the window size and **About**. Click A or B to show that layer's controls; the lamp on each shows whether the layer is on.
- **Layer strip:** the shown layer's on/off switch, engine buttons, volume, pan and key range (Lowest and Highest Key, for splits).
- **Engine page:** the page for the engine the shown layer plays. A page taller than the window scrolls.
  - **Analog:** walnut cheeks and an aluminium face, grouped like a classic monosynth front panel: Controllers, Oscillator Bank, Mixer, Modifiers and Output, with Modulation, Poly-Mod and Performance below.
  - **EMS:** the off-white patch panel. Click a hole in the **Patch Matrix** to insert a pin and click again to pull it out; drag up or down on a pin to set its amount. White pins are full strength, red medium, green light, and a bar across the head means inverted. Drag the joystick (double-click re-centres it). The 16 sequencer steps are at the bottom.
  - **Tapes:** cream and brown, with a tab for each tape set.
  - **Combo Keys:** organ stop tabs for the Lowrey and Solina voices (click to switch a voice, drag up or down to set its level) and nine drawbars for the combo organ (drag down to pull one out, double-click to push it in). The instrument that's playing is lit; the others are dimmed but still editable.
  - **Guitar:** an amp head, the guitar's own controls and a row of stompboxes. A pedal's footswitch turns it on or off by switching its main knob between zero and its last setting.
  - **Rhythm Box:** the 8 x 16 step grid, with each voice's level, tune and decay knobs.
- **Effects strip:** along the bottom (see [Effects](#effects)).
- **Knobs:** drag up or down; double-click resets. Hover to read the value. Every control has a tooltip.
- **Size:** drag the bottom-right corner, or pick 75% to 200% in the top bar. The size and the shown layer are saved with your project.

The typefaces come from your system, chosen to echo early-70s prog sleeves: on a Mac, Baskerville, Futura and Copperplate; on Windows, the nearest installed ones (such as Palatino Linotype and Trebuchet MS). No font files are bundled.

## Effects

The **effects strip** along the bottom of the window is a global chain after both layers, in this order: **Phaser**, **Rotary** speaker, ensemble **Chorus**, multi-head **Echo**, **Spring** reverb, **Hall** reverb and **Gated** reverb. Each unit has an in/out lamp in its title (lit = in) and a **Mix**, and all start switched out. Knob moves are smoothed, and switching an effect in or out fades over about 20 ms, so neither clicks.

- **Rotary**: a Leslie-style speaker with a horn and a drum that each speed up and slow down with their own inertia. Flip the Rotary unit's **Fast** switch mid-chord for the classic swell, as Tony Banks did with Genesis. **Drive** adds the preamp growl, **Horn/Drum** sets the balance and **Spread** sets the stereo mic angle.
- **Echo**: a Binson Echorec-style magnetic drum with 4 playback heads at 1, 2, 3 and 4 times the **Head Spacing**. **Heads** picks the combination and **Swell** sets the feedback. **Echo Sync** locks the spacing to the host tempo (1/16, 1/8, dotted 1/8 or 1/4); the longest spacing is 0.6 s.
- **Gated**: the 80s gated reverb: a big, dense room cut off by a gate after **Hold**, closing over **Release**. **Threshold** sets how loud a hit must be to open it.
- **Chorus** is the Solina-style triple chorus, **Spring** the EMS-style spring tank and **Hall** a smooth 8-line hall with **Size**, **Decay** (seconds), **Damping** and **Pre-Delay**.

## Using the Rhythm Box

- **Pattern Play** sets how the pattern runs. **Off** means MIDI notes only. **Host Sync** follows your DAW's transport and song position, and **Free** runs at **Free Tempo** as soon as the engine is selected.
- **Pattern** picks User or a preset: Mama-Style Gated, Rock, Bossa or Slow Ballad. **Swing** pushes the off-beat sixteenths late, and **Pattern Length** shortens the loop (1-16 steps).
- **Your own patterns:** the 8 x 16 grid on the Rhythm Box page is the **User** pattern. Click steps on and off; they are saved with your project and can be automated. **Copy Pattern to User** copies the selected preset into the grid as a starting point.
- **Mama-Style Setup** loads the preset pattern in the style of the Genesis "Mama" groove: a dark, insistent machine beat at 126 bpm. It sends the kit hard into the built-in gated reverb, then into a dotted-1/8 echo. If Pattern Play is Off, it switches to Free so the groove starts at once; pick Host Sync to lock it to your song. It is an original pattern in that style, not a transcription. For the full effect, add Gated or Hall from the effects strip on top.
- The kit has its own **Gated Reverb Send** (with Size, Hold and Release) and **Echo Send** (Time synced to tempo, plus Feedback), so the drums can be gated and echoed without affecting the other layer.
- The voices are modelled on the CR-78's sound by ear and by its general circuit ideas. They are not circuit-accurate, and nothing has been tuned against a real CR-78.

## Playing the Guitar engine

It plays one note at a time, like a lead line:

- **Slides:** overlap notes (hold the old key while pressing the new one) and the pitch slides with no new pick. Detached notes are picked. Set **Pick Mode** to Always Pick to pick every note.
- **Bends:** use the pitch wheel. The bend range is ±2 by default and goes up to ±12 (**Bend Range**). For whole-step bends, set it to 2 and push the wheel all the way.
- **Vibrato:** the mod wheel and aftertouch add finger vibrato. It bends upward from the note, as a guitarist's does.
- **Feedback:** hold a note and after **Bloom Time** it swells into sustained feedback, by default at the octave (**Bloom Harmonic**).
- **Echo:** for the slow 4-note theme, use **Shine On** and let the notes ring into the echo. **Echo Sync** locks the delay to your DAW tempo.

### Limits

This engine is an approximation. Keep these limits in mind:

- **One string, one note at a time.** It plays no chords, strums, double-stops or unison bends. Notes don't ring on across strings, and one note can't sustain under another.
- **Keys aren't frets.** A guitarist chooses which string a note is played on, and the same pitch sounds different on each. Here every note comes from the same model.
- **No real picking hand.** You can't control pick attack, palm muting, pinch harmonics, string noise or how hard each note is plucked, beyond velocity.
- **Bends and vibrato come from the wheels**, so they won't feel the way pushing a string does. Practice on the wheel helps more than anything.
- **The amp, cabinet and echo are simplified filter-and-saturation models** built from scratch. They're not captures of real equipment, and the cabinet is a filter, not an impulse response.
- **The feedback is a stand-in.** It drives the string from its own motion rather than modelling a real amp and speaker in the room, so it blooms reliably but more evenly than real feedback.
- **The tone hasn't been tuned against the record by ear.** Treat the presets as a starting point and adjust Drive, Middle, Presence and the echo to taste.

## Presets

The preset browser is in the top bar. Pick a category (or **All**), choose a preset from the list, or step through the category with **<** and **>**. The line under the buttons describes the sound the preset is aiming for.

- **Save...** stores the current sound as a user preset: an XML file in `%APPDATA%\Crazy Diamond Machine\Presets` (Windows) or `~/Library/Application Support/Crazy Diamond Machine/Presets` (macOS). User presets show up under **User**, and saving with an existing name replaces that preset.
- **Load...** opens a preset XML file from anywhere, such as one someone sent you.
- Loading a preset sets every control, so nothing carries over from the previous sound. The preset name is saved with your project.

The factory presets are starting points voiced from the instruments' general character. They haven't been matched to the records by ear, so adjust them to taste. Where a preset is named after a song, the patterns and settings are original: nothing is sampled or transcribed. The Rhythm Box presets follow your DAW's transport; on their own, set **Pattern Play** to Free.

### Pink Floyd

- **Shine On Minimoog Lead**: A smooth, singing Minimoog-style lead: two slightly detuned saws through a half-open ladder filter, a little glide and mod-wheel vibrato, into tape echo and a warm hall. Play it legato and let the notes ring.
- **Shine On Solina Pad**: A slow-swelling string-machine pad: Solina violins and violas with a long crescendo and release, the full ensemble chorus and a large hall, as the bed under the long Shine On intro.
- **Gilmour Shine On Guitar**: The Guitar engine's Shine On voicing: compressed neck pickup, a clean but loud valve amp, a long tape echo and a big reverb, with feedback that blooms on held notes. Use the pitch wheel for bends.
- **Wish You Were Here Guitar**: The Guitar engine's Wish You Were Here voicing: a cleaner, drier and brighter lead with a short echo, for melodic lines rather than the big sustained bends.
- **Welcome to the Machine**: An EMS machine throb: oscillator 3 runs as a slow LFO that pulses the filter and the level, under a dark resonant drone that swells in over three seconds and falls away slowly. Hold low notes.
- **On the Run**: A racing EMS sequence: hold a key and an eight-step sixteenth-note pattern runs at the song tempo (the host's, or 120 bpm on its own), transposed by the key you hold. Short gated notes, a resonant filter that sweeps slowly, and a phaser. The pattern is original, not the record's.
- **Any Colour EMS Lead**: A watery EMS lead: saw and square through the diode filter with key tracking, a gentle osc 3 vibrato and filter wobble, spring reverb and a multi-head echo that answers each phrase.
- **Have a Cigar Synth**: A funky, nasal ARP-style synth: pulse and saw with a snappy filter envelope and some resonance, through a slow phaser. Good for short rhythmic stabs and riffs.
- **Echoes Ping**: A sonar-like ping: a pure, bell-like tone with an instant attack and a long fade, through a slow rotary speaker, a long echo and a big hall. Play one high note and let it ring out.
- **Julia Dream Flute**: A gentle, wavering tape flute: the Tapes flute with plenty of wow, flutter and tape character, a soft attack and a small hall. Best for slow, simple melodies.

### Genesis

- **Watcher of the Skies Intro**: Huge, ominous MkII strings-and-brass chords: the combined tape voice with saturation and age, a slightly slow release and a cathedral-sized hall. Hold big, slow chords.
- **Firth of Fifth Strings**: Lyrical tape violins: the 3 Violins voice, slightly bright and steady, with a medium hall. For the sweeping chordal passages.
- **Firth of Fifth Solo**: An expressive ARP Pro Soloist-style lead: a reedy saw and narrow pulse with aftertouch adding vibrato and brightness, slight glide, and an echo and hall. Lean into the keys to sing.
- **Cinema Show Lead**: A nasal, bright mono lead: a narrow pulse against a detuned saw, a lively filter envelope and mod-wheel vibrato, with a touch of phaser and echo. Fast runs and trills work well.
- **Afterglow Choir**: A soaring tape choir: the 8 Choir voice with a soft attack and long release into a very large hall. Hold wide chords and let them bloom.
- **Salmacis Strings**: Dark, mysterious tape strings: worn 3 Violins across the keyboard, with tape cello doubling below middle C. Plenty of wow and flutter and a hall.
- **Mama Pad**: A dark, brooding Prophet-style pad: saw and pulse with a slowly opening filter, a slow attack and release, chorus and a big hall. Sits under the Mama Rhythm Box preset.
- **Mama Rhythm Box**: The Rhythm Box's Mama-style pattern: a dark, insistent machine groove with the kit driven hard into its gated reverb and a dotted-eighth echo. It follows your DAW: press play. On its own, set Pattern Play to Free. The pattern is original, not a transcription.
- **Home by the Sea Arp**: A plucky Prophet-style poly sound for broken-chord patterns, with a tempo-synced dotted-eighth echo that turns what you play into a running figure. There is no arpeggiator: play the pattern yourself.
- **Second Home by the Sea Lead**: A thick unison Prophet-style lead: every voice stacked and detuned on one note, a slightly open filter and a little glide, with echo and hall. Big and singing.

### Beatles

- **Lucy in the Sky Lowrey**: The Lowrey organ's layered voices: harpsichord, vibraharp, guitar and music-box stops with the strong organ vibrato, and a short release. For the chiming intro figure.
- **Strawberry Fields Flute**: The MkII flute: breathy and wobbly, with strong tape wow and flutter, some hiss and a worn tape condition, and only a little room. Play the opening phrase slowly.

### General

- **Fat Mini Bass**: A round, punchy three-oscillator bass: two saws and a sub-octave saw through a low ladder filter with a plucky envelope. Mono and legato.
- **Brass Stab**: A bright, punchy synth-brass stab: two detuned saws with a quick filter blat and a short decay, polyphonic, with a little hall.
- **Tape Cello**: A warm tape cello: the Cello voice, gently aged, with a medium release and a small hall. Good for slow bass lines and counter-melodies.
- **Rotary Organ**: A classic drawbar organ: the first three drawbars out, third-harmonic percussion and key click, through the rotary speaker with a little drive. Switch Rotary Fast for the swell.
- **Phased Strings**: A 70s string machine through a slow phaser: Solina violins, violas and cellos with the ensemble on and a gently sweeping phase shift.
- **EMS Space Drone**: A drifting EMS drone: it sounds as soon as a key is held, with ring modulation and noise into a resonant filter swept very slowly by osc 3, and a wet spring reverb. Hold a note or two.
- **Rock Box**: The Rhythm Box playing its straight rock pattern in time with your DAW (press play; on its own, set Pattern Play to Free), with a little gated reverb on the kit.
- **Sync Lead**: A cutting oscillator-sync lead: osc 2 synced to osc 1 and tuned up a fifth, with the filter envelope sweeping the tone on each note. Mono with a quick glide.

## Download

Builds come from GitHub Actions; nothing needs compiling locally.

**Releases** (recommended): open the repository's **Releases** page and download `CrazyDiamondMachine-<version>-Windows.zip` or `CrazyDiamondMachine-<version>-macOS.zip` from the latest release. Each zip holds the plugins and this README.

**Latest build:** open the **Actions** tab, pick the latest green **Build and Test** run, and download `CrazyDiamondMachine-Windows` or `CrazyDiamondMachine-macOS` under **Artifacts**. That download contains the same kind of zip, named with the commit (`dev-<commit>`). `UI-Screenshots-Windows` and `UI-Screenshots-macOS` hold pictures of every page, rendered by the tests.

To publish a release, set the version in `CMakeLists.txt` (`project(... VERSION x.y.z)`), commit, then push a matching tag: `git tag v1.0.0` and `git push origin v1.0.0`. CI builds both platforms, publishes the release, then downloads the published zips and validates the plugin inside them. A tag that doesn't match the CMake version fails the build.

## Install on Windows

1. Unzip `CrazyDiamondMachine-<version>-Windows.zip` (from an Actions artifact, unzip the download first, then the zip inside it).
2. Copy `Crazy Diamond Machine.vst3` (the whole folder) to `C:\Program Files\Common Files\VST3\`.
3. Rescan plugins in your DAW. It shows up as an instrument from the vendor **R.J.**
4. Standalone: run `Crazy Diamond Machine.exe` from anywhere.

If Windows SmartScreen warns about the unsigned app, choose **More info → Run anyway**.

## Install on macOS

1. Unzip `CrazyDiamondMachine-<version>-macOS.zip` (double-click, or `ditto -x -k CrazyDiamondMachine-<version>-macOS.zip .`). From an Actions artifact, unzip the download first, then the zip inside it.
2. Copy the plugins:
   - `Crazy Diamond Machine.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `Crazy Diamond Machine.component` → `~/Library/Audio/Plug-Ins/Components/`
   - `Crazy Diamond Machine.app` → `/Applications/`
3. The builds are unsigned, so remove the quarantine flag or macOS will block them:

   ```sh
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Crazy Diamond Machine.vst3"
   xattr -cr ~/Library/Audio/Plug-Ins/Components/"Crazy Diamond Machine.component"
   xattr -cr /Applications/"Crazy Diamond Machine.app"
   ```

4. For Logic / GarageBand, refresh the AU cache if the plugin doesn't appear: `killall -9 AudioComponentRegistrar`, then reopen the DAW.
5. Rescan plugins in your DAW. It shows up as an instrument from the vendor **R.J.**

The macOS build is a universal binary (Apple Silicon + Intel), macOS 11 or later.

## Building

CI builds every push (see `.github/workflows/build_and_test.yml`). To build anyway:

```sh
git clone --recurse-submodules <repo-url>
cmake -B Builds -DCMAKE_BUILD_TYPE=Release
cmake --build Builds --config Release
```

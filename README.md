# Crazy Diamond Machine by R.J.

A multi-engine synth instrument (VST3, AU, Standalone). Two layer slots each run an engine with its own volume, pan and key range, so you can stack or split sounds. Engines:

- **Analog**: a virtual-analog subtractive synth with three models. **MINI** has 3 oscillators, a 24 dB ladder filter, mono/legato and glide. **ARP** has a brighter 4-pole filter, sync, PWM and a Pro Soloist aftertouch mode. **PROPHET** is 5-10 voice poly with poly-mod, unison and per-voice slop. All three share 2 LFOs, wheel, aftertouch and velocity routing, adjustable bend range, and an Age knob for analog drift.
- **EMS**: a VCS3 / Synthi AKS-style engine with 3 oscillators, noise, a ring modulator, a gritty 18 dB diode filter, a trapezoid envelope and a spring reverb. A pin matrix routes any source to any destination. It also has an automatable XY joystick (mappable to MIDI CCs) and a 16-step sequencer. The sequencer syncs to the host and can play the engine with no MIDI input. Turn on **Seq On**; **Seq Run** chooses Free, Host Play or Key Held, and with Key Transpose on, a played key transposes the pattern.
- **Tapes**: Mellotron M400 / MkII-style tape sounds made by synthesis: 3 Violins, Cello, Flute, MkII Flute, Male and Female Choir, 8 Choir, Brass and MkII Strings+Brass. Each key behaves like a tape: notes fade out after 8 seconds, with soft attacks and per-key wow and flutter, plus tape saturation and hiss. **Tape Condition** sets per-key tuning and level quirks, and **Speed** works like the tape speed knob (±2 semitones). Velocity is off by default. To play your own samples, click **Load Sample Folder...** on the Layer N Tapes tab and set **Source** to Samples. The folder should hold one WAV per key, named by note (`C3`, `F#4`, `Db2`) or MIDI number (`Flute_060.wav`). The folder is saved with your project.
- **Combo Keys**: three keyboard models.
  - **LOWREY**: a 60s home organ with Harpsichord, Vibraharp, Guitar, Music Box and Flute stops you can layer, plus a strong organ vibrato. The defaults are a starting point for the "Lucy in the Sky with Diamonds" intro tone.
  - **SOLINA**: a string ensemble with Violin, Viola, Cello and Bass tabs (Bass sounds only below C3), slow Crescendo and Sustain, and the triple-BBD ensemble chorus.
  - **COMBO**: a 9-drawbar organ with single-trigger percussion and key click.

  LOWREY and SOLINA use a divide-down tone bank like the originals, so every octave is phase-locked and the vibrato moves all keys together.
- **Guitar**: a keyboard-played electric lead aimed at the "Shine On You Crazy Diamond" tone. A physically modelled string (Strat-style pickups, pick position, string damping, a touch of body resonance) runs through a compressor, light overdrive or fuzz, a clean-loud British valve amp, a 4x12 cabinet filter, tape echo and reverb. Two buttons on the Layer N Guitar tab load the sub-presets: **Shine On** (compressed neck pickup, long echo, big reverb; also the default) and **Wish You Were Here** (cleaner and drier). See [Playing the Guitar engine](#playing-the-guitar-engine).
- **Sine Test**: a plain sine for checking signal flow.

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

## Download

Builds come from GitHub Actions; nothing needs compiling locally.

1. Open the repository's **Actions** tab and pick the latest green **Build and Test** run.
2. Under **Artifacts**, download `CrazyDiamondMachine-Windows` or `CrazyDiamondMachine-macOS`.

## Install on Windows

1. Unzip `CrazyDiamondMachine-Windows.zip`.
2. Copy `Crazy Diamond Machine.vst3` (the whole folder) to `C:\Program Files\Common Files\VST3\`.
3. Rescan plugins in your DAW. It shows up as an instrument from the vendor **R.J.**
4. Standalone: run `Crazy Diamond Machine.exe` from anywhere.

If Windows SmartScreen warns about the unsigned app, choose **More info → Run anyway**.

## Install on macOS

1. Unzip the artifact, then unzip the `CrazyDiamondMachine-macOS.zip` inside it (double-click, or `ditto -x -k CrazyDiamondMachine-macOS.zip .`).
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

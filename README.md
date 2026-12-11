# Crazy Diamond Machine by R.J.

A multi-engine synth instrument (VST3, AU, Standalone). Two layer slots each run an engine with its own volume, pan and key range, so you can stack or split sounds. Engines:

- **Analog**: a virtual-analog subtractive synth with three models. **MINI** has 3 oscillators, a 24 dB ladder filter, mono/legato and glide. **ARP** has a brighter 4-pole filter, sync, PWM and a Pro Soloist aftertouch mode. **PROPHET** is 5-10 voice poly with poly-mod, unison and per-voice slop. All three share 2 LFOs, wheel, aftertouch and velocity routing, adjustable bend range, and an Age knob for analog drift.
- **Sine Test**: a plain sine for checking signal flow.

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

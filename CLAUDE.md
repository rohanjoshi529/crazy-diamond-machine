# Crazy Diamond Machine

Multi-engine synth instrument (VST3, AU, Standalone) built with JUCE + CMake (Pamplejuce layout).
Developer: **R.J.** Personal-use project.

## Rules

1. **Never leave CI red.** R.J. never compiles locally: GitHub Actions is the only build. After every push, watch the run (`gh run watch`) and fix failures before moving on.
2. **`processBlock` must be real-time safe.** No memory allocation, no locks/mutexes, no file I/O, no logging, no waiting on other threads; this applies to everything called from it (layers, engines). Allocate in constructors or `prepareToPlay`.
3. **Every parameter goes through `AudioProcessorValueTreeState` with a stable ID.** Never rename or remove an existing parameter ID (`master_volume`, `layerN_enabled`, `layerN_engine`, `layerN_volume`, `layerN_pan`, `layerN_keyLow`, `layerN_keyHigh`, every Analog engine ID `layerN_an_<key>` from the spec table in `source/engines/AnalogEngine.cpp`, and every EMS ID `layerN_ems_<key>` from `forEachParam` in `source/engines/EmsEngine.cpp`, including the pin-matrix `pin_<source>_<destination>` and sequencer `stepOn/stepPitch/stepFilter<1-16>` keys, and every Tapes ID `layerN_tp_<key>` from `forEachParam` in `source/engines/TapesEngine.cpp`, and every Combo Keys ID `layerN_ck_<key>` from `forEachParam` in `source/engines/ComboKeysEngine.cpp`, including `drawbar1`-`drawbar9`, and every Guitar ID `layerN_gt_<key>` from `forEachParam` in `source/engines/GuitarEngine.cpp`, and every Rhythm Box ID `layerN_rb_<key>` from `forEachParam` in `source/engines/RhythmBoxEngine.cpp`, including the user-pattern steps `u_<voice>_<1-16>`, and every global effect ID `fx_<key>` from `forEachFxParam` in `source/dsp/fx/FxParams.h`). The Tapes sample folder is saved as the `layerN_tapes_folder` state property and the loaded preset name as `preset_name`, and the editor remembers its size and shown layer as `ui_scale` and `ui_layer`: keep those names too. Saved projects and automation depend on them. Engines in `EngineRegistry` are append-only for the same reason, and so are the choice lists stored in parameters (Rhythm Box patterns and voices, echo head combinations). User preset files (`<CrazyDiamondPreset>` wrapping the saved state) depend on the state tag `CrazyDiamondMachineState`, and factory presets refer to parameters by ID, so the preset tests fail if an ID they use disappears.
4. **Never change the plugin code (`CrDm`), manufacturer code (`RjDv`) or bundle ID (`com.rj.crazydiamondmachine`).** It would break every saved DAW project using the plugin.

## Layout

- `CMakeLists.txt`: plugin identity and sources. JUCE is the git submodule in `JUCE/`.
- `source/PluginProcessor.*`: hosts the 2 layer slots, the global effects chain (after the layers, before master volume) and master volume.
- `source/ParameterLayout.*`: the full parameter layout (master, layers, engines, effects), shared by the processor and the preset tests.
- `source/presets/`: `PresetManager` (factory and user presets, XML save/load, category browsing, message thread only) and `FactoryPresets.cpp` (compiled-in presets built with `Builder`; each sets only what defines its sound, everything else resets to default). Unit-tested against the real parameter layout.
- `source/layers/Layer.*`: one slot (engine choice, volume, pan, key range for splits).
- `source/engines/`: `Engine` interface, `EngineRegistry` (append-only list), engines (`SineEngine` test engine, `AnalogEngine` APVTS glue).
- `source/dsp/analog/`: Analog engine DSP core with no APVTS: polyBLEP oscillators, MINI/ARP/PROPHET filters, envelopes, LFOs, `AnalogSynth` voices. Unit-tested.
- `source/dsp/ems/`: EMS (VCS3 / Synthi AKS) DSP core with no APVTS: diode filter, spring reverb, trapezoid envelope, step sequencer, `EmsSynth` (pin matrix, joystick). Unit-tested.
- `source/dsp/tapes/`: Tapes (Mellotron-style) DSP core with no APVTS: `TapesSynth` (synthesised tape voices, 8-second tape, wow/flutter, Speed) and `TapeSampleLibrary` (per-key WAV folder loaded on a background thread, handed to the audio thread lock-free). Unit-tested.
- `source/dsp/combo/`: Combo Keys DSP core with no APVTS: `ComboSynth` (LOWREY / SOLINA on a phase-locked divide-down tone bank, COMBO drawbar organ) and `EnsembleChorus` (Solina-style triple-BBD chorus). Unit-tested.
- `source/dsp/guitar/`: Guitar DSP core with no APVTS: `KarplusString` (extended Karplus-Strong), `GuitarFx` (compressor, drive, valve amp, cabinet filter, tape echo, FDN reverb), `GuitarSynth` (mono legato expression, feedback bloom), factory sub-presets in `GuitarParams.h`. Unit-tested.
- `source/dsp/fx/`: global effects with no APVTS: `FxUnits.h` (phaser, rotary speaker, Echorec-style multi-head echo, FDN hall, gated reverb), `FxChain` (fixed order, per-effect bypass and mix, smoothed controls, click-free bypass fades; reuses `Combo::EnsembleChorus` and `Ems::SpringReverb`), parameter list in `FxParams.h`. Unit-tested.
- `source/dsp/rhythm/`: Rhythm Box DSP core with no APVTS: `DrumKit` voices (resonators, squares, filtered noise) in `DrumVoices.h`, preset patterns and the Mama-style setup in `RhythmParams.h`, `RhythmSynth` (16-step player: Off / Host Sync / Free, swing, gated-reverb and echo sends). Unit-tested.
- `source/dsp/Transport.h`: host tempo/position, read in `processBlock` and passed to engines via `Engine::setTransport`.
- `source/ui/`: the vintage UI, all vector-drawn (no images, no bundled fonts).
  - `Theme.*`: per-panel colours and control styles, typefaces picked from the system (`Fonts`), shared vector art (`Art`: wood, brushed metal, screws, lamps, logo).
  - `VintageLookAndFeel.*`: knob styles (Moog, EMS, Bakelite, chicken-head, pedal, silver), buttons, menus, tooltips, scrollbars.
  - `Controls.*`: `Knob`, `ParamSwitch` (lamp, rocker, organ tab, footswitch, step pad), `ChoiceButtons`, `AmountToggle` (click on/off plus drag amount: EMS pins, organ voice tabs, pedal footswitches), `Drawbar`, `Section`, and the tooltip text for every parameter (`Tooltips`).
  - `EnginePanel.*`: base of every engine page. `finishConstruction()` puts any parameter of the panel's prefix that has no control into a "More" section, and the UI tests fail if that happens, so give a new parameter a real place (and a tooltip line in `Controls.cpp`).
  - Engine pages: `AnalogPanel`, `EmsPanel` (pin matrix, joystick, step grid), `TapesPanel` (voice tabs, sample loader), `ComboPanel` (stop tabs, drawbars), `GuitarPanel` (amp, pedals), `RhythmPanel` (step grid). `FxStrip`: the effects along the bottom.
  - `MainView.*`: the whole window at its design size (1180 x 880): `TopBar` (presets via `PresetBar`, layer A/B `LayerSelector`, master, size, About), `LayerStrip`, one `LayerEnginePage` per layer, `FxStrip`. Engine pages are added in `EngineRegistry` order in `MainView.cpp`, so a new engine needs its page added there.
  - `LayerEnginePage.*`: shows the page of the engine a layer has selected, in a scroll view.
- `source/PluginEditor.*`: scales `MainView` with a transform (75%-200%, fixed aspect, corner resizer) and hosts the tooltip window. `source/AboutBox.*`: the About box.
- `tests/`: Catch2 unit tests for the DSP core, the parameter layout and presets, and the UI (`UiTests.cpp`: every parameter has a control and every control a tooltip, layouts stay inside their panels, and each page renders; the images are uploaded as the `UI-Screenshots-*` CI artifacts). Run by `ctest` in CI before pluginval.
- `.github/workflows/build_and_test.yml`: Windows + macOS (universal) builds, pluginval at strictness 5, artifacts.

## Adding an engine

Keep the DSP in a plain class under `source/dsp/` so it can be unit tested. Implement `Engine` (and `attachToParameters` / a static `addParameters` if it has controls), then append it to `EngineRegistry::getEngineNames()` and `createEngine()`. Every layer instantiates all engines up front, so switching engines never allocates on the audio thread.

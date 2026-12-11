# Crazy Diamond Machine

Multi-engine synth instrument (VST3, AU, Standalone) built with JUCE + CMake (Pamplejuce layout).
Developer: **R.J.** Personal-use project.

## Rules

1. **Never leave CI red.** R.J. never compiles locally: GitHub Actions is the only build. After every push, watch the run (`gh run watch`) and fix failures before moving on.
2. **`processBlock` must be real-time safe.** No memory allocation, no locks/mutexes, no file I/O, no logging, no waiting on other threads; this applies to everything called from it (layers, engines). Allocate in constructors or `prepareToPlay`.
3. **Every parameter goes through `AudioProcessorValueTreeState` with a stable ID.** Never rename or remove an existing parameter ID (`master_volume`, `layerN_enabled`, `layerN_engine`, `layerN_volume`, `layerN_pan`, `layerN_keyLow`, `layerN_keyHigh`, and every Analog engine ID `layerN_an_<key>` from the spec table in `source/engines/AnalogEngine.cpp`). Saved projects and automation depend on them. Engines in `EngineRegistry` are append-only for the same reason.
4. **Never change the plugin code (`CrDm`), manufacturer code (`RjDv`) or bundle ID (`com.rj.crazydiamondmachine`).** It would break every saved DAW project using the plugin.

## Layout

- `CMakeLists.txt`: plugin identity and sources. JUCE is the git submodule in `JUCE/`.
- `source/PluginProcessor.*`: hosts the 2 layer slots and master volume.
- `source/layers/Layer.*`: one slot (engine choice, volume, pan, key range for splits).
- `source/engines/`: `Engine` interface, `EngineRegistry` (append-only list), engines (`SineEngine` test engine, `AnalogEngine` APVTS glue).
- `source/dsp/analog/`: Analog engine DSP core with no APVTS: polyBLEP oscillators, MINI/ARP/PROPHET filters, envelopes, LFOs, `AnalogSynth` voices. Unit-tested.
- `source/ui/EngineParamsPanel.*`: auto-generated knob grid for an engine's parameters.
- `tests/`: Catch2 unit tests for the DSP core (run by `ctest` in CI before pluginval).
- `source/PluginEditor.*`, `source/AboutBox.*`: UI and the About box.
- `.github/workflows/build_and_test.yml`: Windows + macOS (universal) builds, pluginval at strictness 5, artifacts.

## Adding an engine

Keep the DSP in a plain class under `source/dsp/` so it can be unit tested. Implement `Engine` (and `attachToParameters` / a static `addParameters` if it has controls), then append it to `EngineRegistry::getEngineNames()` and `createEngine()`. Every layer instantiates all engines up front, so switching engines never allocates on the audio thread.

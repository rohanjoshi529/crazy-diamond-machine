#include "FactoryPresets.h"
#include "engines/GuitarEngine.h"
#include "engines/RhythmBoxEngine.h"

/*
    Factory presets. Each one sets only what defines its sound: every other parameter
    returns to its default when it loads. Values are in real units (Hz, seconds, dB,
    choice indices). They are starting points voiced from the parameter ranges and the
    engines' design, not matched to the records by ear.

    Choice indices used below:
      Analog model:   0 MINI, 1 ARP, 2 PROPHET       Analog waves: 0 Saw, 1 Pulse, 2 Triangle
      Tapes voice:    0 3 Violins, 1 Cello, 2 Flute, 3 MkII Flute, 4 Male Choir,
                      5 Female Choir, 6 8 Choir, 7 Brass, 8 MkII Strings+Brass
      Combo model:    0 LOWREY, 1 SOLINA, 2 COMBO
      EMS seq run:    0 Free, 1 Host Play, 2 Key Held  EMS seq rate: 3 = 1/16
      FX echo heads:  0 "1", 4 "1+2", 7 "1+3", 9 "1+2+3", 11 "1+2+3+4"
      FX echo sync:   0 Free, 1 1/16, 2 1/8, 3 1/8 Dotted, 4 1/4
      Rhythm play:    0 Off, 1 Host Sync, 2 Free      Rhythm pattern: 1 Mama-Style, 2 Rock
*/

namespace CrazyDiamondMachine::Presets
{
    Builder& Builder::layer (int layerIndex, EngineIndex engine, float volumeDb, float pan, int keyLow, int keyHigh)
    {
        const auto p = prefix (layerIndex);
        set (p + "enabled", 1.0f);
        set (p + "engine", (float) engine);
        set (p + "volume", volumeDb);
        set (p + "pan", pan);
        set (p + "keyLow", (float) keyLow);
        return set (p + "keyHigh", (float) keyHigh);
    }

    namespace
    {
        // Shared building blocks -------------------------------------------------

        void hall (Builder& b, float mix, float size, float decay, float damping = 0.4f, float preDelay = 0.02f)
        {
            b.fx ("hall_bypass", 0).fx ("hall_mix", mix).fx ("hall_size", size).fx ("hall_decay", decay)
             .fx ("hall_damping", damping).fx ("hall_predelay", preDelay);
        }

        void echo (Builder& b, float mix, float heads, float sync, float swell, float time = 0.18f, float tone = 0.0f)
        {
            b.fx ("echo_bypass", 0).fx ("echo_mix", mix).fx ("echo_heads", heads).fx ("echo_sync", sync)
             .fx ("echo_swell", swell).fx ("echo_time", time).fx ("echo_tone", tone);
        }

        void minimoogLead (Builder& b, int l)
        {
            b.an (l, "model", 0)
             .an (l, "osc1Wave", 0).an (l, "osc1Level", 1.0f)
             .an (l, "osc2Wave", 0).an (l, "osc2Level", 0.8f).an (l, "osc2Fine", 6.0f)
             .an (l, "osc3Level", 0.0f)
             .an (l, "cutoff", 1400.0f).an (l, "resonance", 0.2f).an (l, "drive", 0.3f)
             .an (l, "filterEnvAmount", 0.35f).an (l, "keyTrack", 0.6f)
             .an (l, "fAttack", 0.02f).an (l, "fDecay", 0.8f).an (l, "fSustain", 0.45f).an (l, "fRelease", 0.4f)
             .an (l, "aAttack", 0.01f).an (l, "aDecay", 0.5f).an (l, "aSustain", 0.9f).an (l, "aRelease", 0.35f)
             .an (l, "glide", 0.08f).an (l, "legato", 1)
             .an (l, "lfo1Rate", 5.5f).an (l, "lfo1Pitch", 0.35f).an (l, "wheelLfo", 1.0f)
             .an (l, "atVibrato", 0.4f).an (l, "bendRange", 2);
        }

        void prophetPoly (Builder& b, int l, int voices = 8)
        {
            b.an (l, "model", 2).an (l, "voices", (float) voices).an (l, "legato", 0).an (l, "slop", 0.35f);
        }

        void tapes (Builder& b, int l, int voice, float wow, float flutter, float condition, float tone = 0.0f)
        {
            b.tp (l, "voice", (float) voice).tp (l, "wow", wow).tp (l, "flutter", flutter)
             .tp (l, "condition", condition).tp (l, "tone", tone);
        }

        void solina (Builder& b, int l, float violin, float viola, float cello, float crescendo, float sustain, float tone)
        {
            b.ck (l, "model", 1).ck (l, "solViolin", violin).ck (l, "solViola", viola).ck (l, "solCello", cello)
             .ck (l, "solBass", 0.0f).ck (l, "solCrescendo", crescendo).ck (l, "solSustain", sustain)
             .ck (l, "solEnsemble", 1.0f).ck (l, "solTone", tone);
        }

        void emsSequence (Builder& b, int l, const float (&pitches)[8], const float (&filters)[8])
        {
            b.ems (l, "seqOn", 1).ems (l, "seqSteps", 8);
            for (int i = 0; i < 16; ++i)
            {
                const auto n = juce::String (i + 1);
                b.set (Builder::prefix (l) + "ems_stepOn" + n, 1.0f);
                b.set (Builder::prefix (l) + "ems_stepPitch" + n, pitches[i % 8]);
                b.set (Builder::prefix (l) + "ems_stepFilter" + n, filters[i % 8]);
            }
        }
    }

    const std::vector<FactoryPreset>& getFactoryPresets()
    {
        static const std::vector<FactoryPreset> presets {
            //==========================================================================
            // PINK FLOYD
            { "Shine On Minimoog Lead", "Pink Floyd",
              "A smooth, singing Minimoog-style lead: two slightly detuned saws through a half-open ladder "
              "filter, a little glide and mod-wheel vibrato, into tape echo and a warm hall. Play it legato "
              "and let the notes ring.",
              [] (Builder& b)
              {
                  b.layer (0, Analog);
                  minimoogLead (b, 0);
                  echo (b, 0.25f, 0, 3, 0.35f);
                  hall (b, 0.25f, 0.75f, 3.0f);
              } },

            { "Shine On Solina Pad", "Pink Floyd",
              "A slow-swelling string-machine pad: Solina violins and violas with a long crescendo and release, "
              "the full ensemble chorus and a large hall, as the bed under the long Shine On intro.",
              [] (Builder& b)
              {
                  b.layer (0, ComboKeys);
                  solina (b, 0, 1.0f, 0.7f, 0.4f, 0.9f, 2.2f, -0.15f);
                  hall (b, 0.35f, 0.85f, 4.5f, 0.5f, 0.03f);
              } },

            { "Gilmour Shine On Guitar", "Pink Floyd",
              "The Guitar engine's Shine On voicing: compressed neck pickup, a clean but loud valve amp, a long "
              "tape echo and a big reverb, with feedback that blooms on held notes. Use the pitch wheel for bends.",
              [] (Builder& b)
              {
                  b.layer (0, Guitar);
                  b.set (GuitarEngine::getValues (0, Guitar::makePreset (Guitar::Preset::ShineOn)));
              } },

            { "Wish You Were Here Guitar", "Pink Floyd",
              "The Guitar engine's Wish You Were Here voicing: a cleaner, drier and brighter lead with a short "
              "echo, for melodic lines rather than the big sustained bends.",
              [] (Builder& b)
              {
                  b.layer (0, Guitar);
                  b.set (GuitarEngine::getValues (0, Guitar::makePreset (Guitar::Preset::WishYouWereHere)));
              } },

            { "Welcome to the Machine", "Pink Floyd",
              "An EMS machine throb: oscillator 3 runs as a slow LFO that pulses the filter and the level, under a "
              "dark resonant drone that swells in over three seconds and falls away slowly. Hold low notes.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Ems);
                  b.ems (l, "osc1Sine", 0.3f).ems (l, "osc1Saw", 0.8f)
                   .ems (l, "osc2Tune", -12).ems (l, "osc2Square", 0.5f).ems (l, "osc2Shape", 0.35f)
                   .ems (l, "osc3Rate", 1.9f).ems (l, "osc3Tri", 1.0f).ems (l, "osc3Square", 0.0f)
                   .ems (l, "cutoff", 420.0f).ems (l, "resonance", 0.55f).ems (l, "filterKeyTrack", 0.3f)
                   .ems (l, "envAttack", 3.0f).ems (l, "envOn", 5.0f).ems (l, "envDecay", 4.0f).ems (l, "envOff", 2.5f)
                   .ems (l, "reverbMix", 0.35f).ems (l, "reverbDecay", 0.7f).ems (l, "drift", 0.4f);
                  b.emsPin (l, "osc1", "filterIn", 0.6f).emsPin (l, "osc2", "filterIn", 0.5f)
                   .emsPin (l, "osc3", "cutoff", 0.35f).emsPin (l, "osc3", "level", -0.4f)
                   .emsPin (l, "env", "cutoff", 0.5f);
                  hall (b, 0.3f, 0.8f, 4.0f);
              } },

            { "On the Run", "Pink Floyd",
              "A racing EMS sequence: hold a key and an eight-step sixteenth-note pattern runs at the song tempo "
              "(the host's, or 120 bpm on its own), transposed by the key you hold. Short gated notes, a resonant "
              "filter that sweeps slowly, and a phaser. The pattern is original, not the record's.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Ems);
                  b.ems (l, "osc1Sine", 0.0f).ems (l, "osc1Saw", 0.7f)
                   .ems (l, "osc2Square", 0.5f).ems (l, "osc2Shape", 0.3f).ems (l, "osc2Fine", 6.0f)
                   .ems (l, "osc3Rate", 0.15f).ems (l, "osc3Tri", 1.0f)
                   .ems (l, "cutoff", 700.0f).ems (l, "resonance", 0.6f).ems (l, "filterKeyTrack", 0.5f)
                   .ems (l, "envAttack", 0.002f).ems (l, "envOn", 0.05f).ems (l, "envDecay", 0.15f).ems (l, "envOff", 0.1f)
                   .ems (l, "seqRun", 2).ems (l, "seqRate", 3).ems (l, "seqGate", 0.4f)
                   .ems (l, "seqTranspose", 1).ems (l, "seqFilterAmt", 2.0f).ems (l, "reverbMix", 0.15f);
                  b.emsPin (l, "env", "cutoff", 0.45f).emsPin (l, "osc3", "cutoff", 0.15f);
                  emsSequence (b, l, { 0, 3, 7, 5, 10, 7, 12, 3 }, { 0.8f, 0.2f, 0.5f, 0.2f, 0.9f, 0.3f, 0.6f, 0.2f });
                  b.fx ("phaser_bypass", 0).fx ("phaser_mix", 0.5f).fx ("phaser_rate", 0.12f).fx ("phaser_depth", 0.8f)
                   .fx ("phaser_feedback", 0.5f);
                  hall (b, 0.15f, 0.6f, 2.0f);
              } },

            { "Any Colour EMS Lead", "Pink Floyd",
              "A watery EMS lead: saw and square through the diode filter with key tracking, a gentle osc 3 "
              "vibrato and filter wobble, spring reverb and a multi-head echo that answers each phrase.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Ems);
                  b.ems (l, "osc1Sine", 0.2f).ems (l, "osc1Saw", 0.8f)
                   .ems (l, "osc2Square", 0.5f).ems (l, "osc2Fine", 8.0f)
                   .ems (l, "osc3Rate", 5.5f).ems (l, "osc3Tri", 1.0f)
                   .ems (l, "cutoff", 1500.0f).ems (l, "resonance", 0.5f).ems (l, "filterKeyTrack", 0.8f)
                   .ems (l, "envAttack", 0.01f).ems (l, "envOn", 5.0f).ems (l, "envDecay", 0.6f).ems (l, "envOff", 0.4f)
                   .ems (l, "reverbMix", 0.3f);
                  b.emsPin (l, "osc3", "osc1Pitch", 0.004f).emsPin (l, "osc3", "osc2Pitch", 0.004f)
                   .emsPin (l, "osc3", "cutoff", 0.15f).emsPin (l, "env", "cutoff", 0.3f);
                  echo (b, 0.3f, 7, 3, 0.4f);
                  hall (b, 0.2f, 0.7f, 2.5f);
              } },

            { "Have a Cigar Synth", "Pink Floyd",
              "A funky, nasal ARP-style synth: pulse and saw with a snappy filter envelope and some resonance, "
              "through a slow phaser. Good for short rhythmic stabs and riffs.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  b.an (l, "model", 1)
                   .an (l, "osc1Wave", 1).an (l, "pulseWidth", 0.35f).an (l, "osc2Wave", 0).an (l, "osc2Level", 0.6f)
                   .an (l, "cutoff", 900.0f).an (l, "resonance", 0.45f).an (l, "filterEnvAmount", 0.6f)
                   .an (l, "fAttack", 0.003f).an (l, "fDecay", 0.25f).an (l, "fSustain", 0.2f)
                   .an (l, "aDecay", 0.4f).an (l, "aSustain", 0.7f).an (l, "aRelease", 0.12f)
                   .an (l, "velCutoff", 1.0f);
                  b.fx ("phaser_bypass", 0).fx ("phaser_mix", 0.5f).fx ("phaser_rate", 0.3f).fx ("phaser_depth", 0.7f);
                  hall (b, 0.15f, 0.5f, 1.5f);
              } },

            { "Echoes Ping", "Pink Floyd",
              "A sonar-like ping: a pure, bell-like tone with an instant attack and a long fade, through a slow "
              "rotary speaker, a long echo and a big hall. Play one high note and let it ring out.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  prophetPoly (b, l, 6);
                  b.an (l, "osc1Wave", 2).an (l, "osc2Wave", 2).an (l, "osc2Semi", 12).an (l, "osc2Level", 0.25f)
                   .an (l, "osc2Fine", 0.0f).an (l, "cutoff", 3500.0f).an (l, "resonance", 0.1f)
                   .an (l, "filterEnvAmount", 0.2f).an (l, "fDecay", 1.5f).an (l, "fSustain", 0.0f)
                   .an (l, "aAttack", 0.001f).an (l, "aDecay", 2.5f).an (l, "aSustain", 0.0f).an (l, "aRelease", 2.5f)
                   .an (l, "slop", 0.1f);
                  b.fx ("rotary_bypass", 0).fx ("rotary_mix", 0.8f).fx ("rotary_fast", 0).fx ("rotary_drive", 0.1f);
                  echo (b, 0.3f, 0, 4, 0.45f);
                  hall (b, 0.4f, 0.9f, 6.0f, 0.3f, 0.04f);
              } },

            { "Julia Dream Flute", "Pink Floyd",
              "A gentle, wavering tape flute: the Tapes flute with plenty of wow, flutter and tape character, a "
              "soft attack and a small hall. Best for slow, simple melodies.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 2, 0.4f, 0.35f, 0.4f, -0.1f);
                  b.tp (0, "attack", 0.05f).tp (0, "saturation", 0.25f).tp (0, "hiss", 0.15f);
                  hall (b, 0.25f, 0.6f, 2.5f);
              } },

            //==========================================================================
            // GENESIS
            { "Watcher of the Skies Intro", "Genesis",
              "Huge, ominous MkII strings-and-brass chords: the combined tape voice with saturation and age, a "
              "slightly slow release and a cathedral-sized hall. Hold big, slow chords.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 8, 0.25f, 0.25f, 0.35f);
                  b.tp (0, "saturation", 0.4f).tp (0, "release", 0.5f);
                  hall (b, 0.35f, 0.9f, 5.0f, 0.35f, 0.04f);
              } },

            { "Firth of Fifth Strings", "Genesis",
              "Lyrical tape violins: the 3 Violins voice, slightly bright and steady, with a medium hall. For "
              "the sweeping chordal passages.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 0, 0.2f, 0.2f, 0.25f, 0.1f);
                  b.tp (0, "release", 0.45f);
                  hall (b, 0.3f, 0.8f, 3.5f);
              } },

            { "Firth of Fifth Solo", "Genesis",
              "An expressive ARP Pro Soloist-style lead: a reedy saw and narrow pulse with aftertouch adding "
              "vibrato and brightness, slight glide, and an echo and hall. Lean into the keys to sing.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  b.an (l, "model", 1).an (l, "arpSoloist", 1)
                   .an (l, "osc1Wave", 0).an (l, "osc2Wave", 1).an (l, "pulseWidth", 0.3f).an (l, "osc2Level", 0.5f)
                   .an (l, "osc2Fine", 5.0f)
                   .an (l, "cutoff", 1700.0f).an (l, "resonance", 0.35f).an (l, "filterEnvAmount", 0.3f)
                   .an (l, "fDecay", 0.6f).an (l, "fSustain", 0.5f)
                   .an (l, "aSustain", 0.9f).an (l, "aRelease", 0.3f)
                   .an (l, "legato", 1).an (l, "glide", 0.05f)
                   .an (l, "lfo1Rate", 5.8f).an (l, "lfo1Pitch", 0.3f).an (l, "atVibrato", 0.6f).an (l, "atCutoff", 0.8f);
                  echo (b, 0.2f, 0, 3, 0.3f);
                  hall (b, 0.25f, 0.75f, 3.0f);
              } },

            { "Cinema Show Lead", "Genesis",
              "A nasal, bright mono lead: a narrow pulse against a detuned saw, a lively filter envelope and "
              "mod-wheel vibrato, with a touch of phaser and echo. Fast runs and trills work well.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  b.an (l, "model", 1).an (l, "arpSoloist", 1)
                   .an (l, "osc1Wave", 1).an (l, "pulseWidth", 0.22f).an (l, "osc2Wave", 0).an (l, "osc2Level", 0.6f)
                   .an (l, "osc2Fine", -6.0f)
                   .an (l, "cutoff", 2200.0f).an (l, "resonance", 0.3f).an (l, "filterEnvAmount", 0.35f)
                   .an (l, "fDecay", 0.6f).an (l, "fSustain", 0.6f)
                   .an (l, "legato", 1).an (l, "glide", 0.03f)
                   .an (l, "lfo1Rate", 5.8f).an (l, "lfo1Pitch", 0.35f).an (l, "wheelLfo", 1.0f);
                  b.fx ("phaser_bypass", 0).fx ("phaser_mix", 0.3f).fx ("phaser_rate", 0.25f);
                  echo (b, 0.18f, 0, 2, 0.25f);
                  hall (b, 0.2f, 0.7f, 2.5f);
              } },

            { "Afterglow Choir", "Genesis",
              "A soaring tape choir: the 8 Choir voice with a soft attack and long release into a very large "
              "hall. Hold wide chords and let them bloom.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 6, 0.3f, 0.25f, 0.3f);
                  b.tp (0, "attack", 0.1f).tp (0, "release", 0.8f);
                  hall (b, 0.4f, 0.95f, 5.5f, 0.35f, 0.04f);
              } },

            { "Salmacis Strings", "Genesis",
              "Dark, mysterious tape strings: worn 3 Violins across the keyboard, with tape cello doubling below "
              "middle C. Plenty of wow and flutter and a hall.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 0, 0.4f, 0.35f, 0.45f, -0.3f);
                  b.tp (0, "saturation", 0.35f);
                  b.layer (1, Tapes, -6.0f, 0.0f, 0, 59);
                  tapes (b, 1, 1, 0.35f, 0.3f, 0.4f, -0.2f);
                  hall (b, 0.3f, 0.8f, 3.5f);
              } },

            { "Mama Pad", "Genesis",
              "A dark, brooding Prophet-style pad: saw and pulse with a slowly opening filter, a slow attack and "
              "release, chorus and a big hall. Sits under the Mama Rhythm Box preset.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  prophetPoly (b, l, 8);
                  b.an (l, "osc1Wave", 0).an (l, "osc2Wave", 1).an (l, "pulseWidth", 0.4f).an (l, "osc2Fine", 8.0f)
                   .an (l, "cutoff", 700.0f).an (l, "resonance", 0.3f).an (l, "filterEnvAmount", 0.25f)
                   .an (l, "fAttack", 1.2f).an (l, "fDecay", 2.0f).an (l, "fSustain", 0.6f).an (l, "fRelease", 1.5f)
                   .an (l, "aAttack", 0.6f).an (l, "aSustain", 1.0f).an (l, "aRelease", 1.5f).an (l, "slop", 0.4f);
                  b.fx ("chorus_bypass", 0).fx ("chorus_mix", 0.4f);
                  hall (b, 0.35f, 0.8f, 4.0f);
              } },

            { "Mama Rhythm Box", "Genesis",
              "The Rhythm Box's Mama-style pattern: a dark, insistent machine groove with the kit driven hard into "
              "its gated reverb and a dotted-eighth echo. It follows your DAW: press play. On its own, set Pattern "
              "Play to Free. The pattern is original, not a transcription.",
              [] (Builder& b)
              {
                  b.layer (0, RhythmBox);
                  Rhythm::Params p;
                  Rhythm::applyMamaSetup (p);
                  p.playMode = (float) Rhythm::PlayMode::HostSync;
                  b.set (RhythmBoxEngine::getValues (0, p));
              } },

            { "Home by the Sea Arp", "Genesis",
              "A plucky Prophet-style poly sound for broken-chord patterns, with a tempo-synced dotted-eighth echo "
              "that turns what you play into a running figure. There is no arpeggiator: play the pattern yourself.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  prophetPoly (b, l, 8);
                  b.an (l, "osc1Wave", 1).an (l, "pulseWidth", 0.45f).an (l, "osc2Wave", 0).an (l, "osc2Fine", 6.0f)
                   .an (l, "cutoff", 900.0f).an (l, "resonance", 0.45f).an (l, "filterEnvAmount", 0.55f)
                   .an (l, "fAttack", 0.002f).an (l, "fDecay", 0.22f).an (l, "fSustain", 0.0f)
                   .an (l, "aAttack", 0.002f).an (l, "aDecay", 0.5f).an (l, "aSustain", 0.2f).an (l, "aRelease", 0.3f);
                  echo (b, 0.4f, 0, 3, 0.3f);
                  b.fx ("chorus_bypass", 0).fx ("chorus_mix", 0.3f);
                  hall (b, 0.2f, 0.6f, 2.0f);
              } },

            { "Second Home by the Sea Lead", "Genesis",
              "A thick unison Prophet-style lead: every voice stacked and detuned on one note, a slightly open "
              "filter and a little glide, with echo and hall. Big and singing.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  prophetPoly (b, l, 6);
                  b.an (l, "unison", 1).an (l, "unisonDetune", 0.25f).an (l, "legato", 1).an (l, "glide", 0.04f)
                   .an (l, "osc1Wave", 0).an (l, "osc2Wave", 0).an (l, "osc2Semi", 12).an (l, "osc2Level", 0.5f)
                   .an (l, "cutoff", 2000.0f).an (l, "resonance", 0.3f).an (l, "filterEnvAmount", 0.25f)
                   .an (l, "aSustain", 1.0f).an (l, "aRelease", 0.35f)
                   .an (l, "lfo1Rate", 5.5f).an (l, "lfo1Pitch", 0.3f);
                  echo (b, 0.25f, 0, 3, 0.35f);
                  hall (b, 0.3f, 0.75f, 3.0f);
              } },

            //==========================================================================
            // BEATLES
            { "Lucy in the Sky Lowrey", "Beatles",
              "The Lowrey organ's layered voices: harpsichord, vibraharp, guitar and music-box stops with the "
              "strong organ vibrato, and a short release. For the chiming intro figure.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, ComboKeys);
                  b.ck (l, "model", 0).ck (l, "lwHarpsichord", 0.8f).ck (l, "lwVibraharp", 0.6f).ck (l, "lwGuitar", 0.4f)
                   .ck (l, "lwMusicBox", 0.5f).ck (l, "lwFlute", 0.0f).ck (l, "lwVibratoDepth", 0.7f)
                   .ck (l, "lwVibratoRate", 6.3f).ck (l, "lwSustain", 0.6f).ck (l, "lwBrilliance", 0.2f);
                  hall (b, 0.15f, 0.5f, 1.5f);
              } },

            { "Strawberry Fields Flute", "Beatles",
              "The MkII flute: breathy and wobbly, with strong tape wow and flutter, some hiss and a worn tape "
              "condition, and only a little room. Play the opening phrase slowly.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 3, 0.45f, 0.4f, 0.45f, -0.05f);
                  b.tp (0, "hiss", 0.2f).tp (0, "saturation", 0.3f);
                  hall (b, 0.15f, 0.45f, 1.5f);
              } },

            //==========================================================================
            // GENERAL
            { "Fat Mini Bass", "General",
              "A round, punchy three-oscillator bass: two saws and a sub-octave saw through a low ladder filter "
              "with a plucky envelope. Mono and legato.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  b.an (l, "model", 0)
                   .an (l, "osc1Wave", 0).an (l, "osc2Wave", 0).an (l, "osc2Level", 0.8f).an (l, "osc2Fine", 5.0f)
                   .an (l, "osc3Wave", 0).an (l, "osc3Level", 0.7f).an (l, "osc3Semi", -12)
                   .an (l, "cutoff", 380.0f).an (l, "resonance", 0.35f).an (l, "drive", 0.4f)
                   .an (l, "filterEnvAmount", 0.55f).an (l, "fAttack", 0.002f).an (l, "fDecay", 0.3f).an (l, "fSustain", 0.15f)
                   .an (l, "aAttack", 0.002f).an (l, "aSustain", 1.0f).an (l, "aRelease", 0.08f).an (l, "legato", 1);
              } },

            { "Brass Stab", "General",
              "A bright, punchy synth-brass stab: two detuned saws with a quick filter blat and a short decay, "
              "polyphonic, with a little hall.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  prophetPoly (b, l, 8);
                  b.an (l, "osc1Wave", 0).an (l, "osc2Wave", 0).an (l, "osc2Fine", 9.0f)
                   .an (l, "cutoff", 600.0f).an (l, "resonance", 0.15f).an (l, "filterEnvAmount", 0.65f)
                   .an (l, "fAttack", 0.03f).an (l, "fDecay", 0.35f).an (l, "fSustain", 0.35f)
                   .an (l, "aAttack", 0.01f).an (l, "aDecay", 0.4f).an (l, "aSustain", 0.6f).an (l, "aRelease", 0.15f);
                  hall (b, 0.2f, 0.6f, 1.8f);
              } },

            { "Tape Cello", "General",
              "A warm tape cello: the Cello voice, gently aged, with a medium release and a small hall. Good for "
              "slow bass lines and counter-melodies.",
              [] (Builder& b)
              {
                  b.layer (0, Tapes);
                  tapes (b, 0, 1, 0.25f, 0.25f, 0.3f);
                  b.tp (0, "release", 0.4f);
                  hall (b, 0.2f, 0.6f, 2.2f);
              } },

            { "Rotary Organ", "General",
              "A classic drawbar organ: the first three drawbars out, third-harmonic percussion and key click, "
              "through the rotary speaker with a little drive. Switch Rotary Fast for the swell.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, ComboKeys);
                  b.ck (l, "model", 2).ck (l, "drawbar1", 8).ck (l, "drawbar2", 8).ck (l, "drawbar3", 8)
                   .ck (l, "drawbar4", 0).ck (l, "percOn", 1).ck (l, "percHarmonic", 1).ck (l, "percDecay", 0)
                   .ck (l, "keyClick", 0.4f).ck (l, "cmDrive", 0.3f);
                  b.fx ("rotary_bypass", 0).fx ("rotary_mix", 1.0f).fx ("rotary_fast", 0).fx ("rotary_drive", 0.35f);
                  hall (b, 0.12f, 0.5f, 1.5f);
              } },

            { "Phased Strings", "General",
              "A 70s string machine through a slow phaser: Solina violins, violas and cellos with the ensemble "
              "on and a gently sweeping phase shift.",
              [] (Builder& b)
              {
                  b.layer (0, ComboKeys);
                  solina (b, 0, 1.0f, 0.8f, 0.6f, 0.4f, 1.2f, 0.1f);
                  b.fx ("phaser_bypass", 0).fx ("phaser_mix", 0.5f).fx ("phaser_rate", 0.1f).fx ("phaser_depth", 0.8f)
                   .fx ("phaser_feedback", 0.45f);
                  hall (b, 0.25f, 0.7f, 2.8f);
              } },

            { "EMS Space Drone", "General",
              "A drifting EMS drone: it sounds as soon as a key is held, with ring modulation and noise into a "
              "resonant filter swept very slowly by osc 3, and a wet spring reverb. Hold a note or two.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Ems);
                  b.ems (l, "envVca", 0.0f).ems (l, "osc1Sine", 0.6f).ems (l, "osc1Saw", 0.3f)
                   .ems (l, "osc2Tune", 7).ems (l, "osc2Tri", 0.6f).ems (l, "osc2Square", 0.2f)
                   .ems (l, "osc3Rate", 0.07f).ems (l, "osc3Tri", 1.0f).ems (l, "noiseColour", -0.5f)
                   .ems (l, "cutoff", 900.0f).ems (l, "resonance", 0.7f)
                   .ems (l, "reverbMix", 0.5f).ems (l, "reverbDecay", 0.85f).ems (l, "drift", 0.6f);
                  b.emsPin (l, "ring", "filterIn", 0.5f).emsPin (l, "noise", "filterIn", 0.15f)
                   .emsPin (l, "osc3", "cutoff", 0.4f).emsPin (l, "env", "cutoff", 0.0f);
                  hall (b, 0.3f, 0.9f, 6.0f);
              } },

            { "Rock Box", "General",
              "The Rhythm Box playing its straight rock pattern in time with your DAW (press play; on its own, set "
              "Pattern Play to Free), with a little gated reverb on the kit.",
              [] (Builder& b)
              {
                  b.layer (0, RhythmBox);
                  b.rb (0, "playMode", 1).rb (0, "pattern", 2).rb (0, "gatedSend", 0.3f);
              } },

            { "Sync Lead", "General",
              "A cutting oscillator-sync lead: osc 2 synced to osc 1 and tuned up a fifth, with the filter envelope "
              "sweeping the tone on each note. Mono with a quick glide.",
              [] (Builder& b)
              {
                  const int l = 0;
                  b.layer (l, Analog);
                  b.an (l, "model", 0).an (l, "sync", 1)
                   .an (l, "osc1Wave", 0).an (l, "osc1Level", 0.5f).an (l, "osc2Wave", 0).an (l, "osc2Level", 1.0f)
                   .an (l, "osc2Semi", 7).an (l, "osc2Fine", 0.0f)
                   .an (l, "cutoff", 2500.0f).an (l, "resonance", 0.2f).an (l, "filterEnvAmount", 0.4f)
                   .an (l, "fDecay", 0.4f).an (l, "fSustain", 0.4f)
                   .an (l, "legato", 1).an (l, "glide", 0.03f).an (l, "lfo1Pitch", 0.3f);
                  echo (b, 0.15f, 0, 2, 0.25f);
                  hall (b, 0.15f, 0.6f, 2.0f);
              } },
        };
        return presets;
    }

    juce::StringArray getFactoryCategories()
    {
        return { "Pink Floyd", "Genesis", "Beatles", "General" };
    }

    std::map<juce::String, float> buildFactoryPreset (const FactoryPreset& preset)
    {
        Builder b;
        b.set ("layer2_enabled", 0.0f); // a preset uses only the layers it sets up
        preset.build (b);
        return b.values;
    }
}

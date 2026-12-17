#include "Controls.h"
#include <cstring>
#include <map>

namespace CrazyDiamondMachine
{
    //==============================================================================
    namespace Tooltips
    {
        namespace
        {
            const std::map<juce::String, const char*>& table()
            {
                static const std::map<juce::String, const char*> help {
                    // Layers and master
                    { "layer:enabled", "Switches this layer on or off." },
                    { "layer:engine", "The sound engine this layer plays." },
                    { "layer:volume", "Layer volume." },
                    { "layer:pan", "Layer position in the stereo field." },
                    { "layer:keyLow", "Lowest key this layer plays. Set two layers to different ranges for a split." },
                    { "layer:keyHigh", "Highest key this layer plays." },
                    { "layer:master_volume", "Master output volume, after the effects." },

                    // Analog
                    { "an:model", "Filter and voice character: MINI, ARP or PROPHET." },
                    { "an:osc1Wave", "Oscillator 1 waveform." },
                    { "an:osc2Wave", "Oscillator 2 waveform." },
                    { "an:osc3Wave", "Oscillator 3 waveform." },
                    { "an:osc1Level", "Mixer level of oscillator 1." },
                    { "an:osc2Level", "Mixer level of oscillator 2." },
                    { "an:osc3Level", "Mixer level of oscillator 3." },
                    { "an:osc2Semi", "Oscillator 2 tuning in semitones." },
                    { "an:osc3Semi", "Oscillator 3 tuning in semitones." },
                    { "an:osc2Fine", "Oscillator 2 fine tuning in cents: small offsets give the slow beating of a detuned analog." },
                    { "an:osc3Fine", "Oscillator 3 fine tuning in cents." },
                    { "an:noiseLevel", "White noise in the mixer." },
                    { "an:pulseWidth", "Width of the pulse wave (0.5 is square)." },
                    { "an:pwmAmount", "Pulse-width modulation from LFO 1." },
                    { "an:sync", "Hard-syncs oscillator 2 to oscillator 1 for tearing, vocal sweeps." },
                    { "an:cutoff", "Filter cutoff frequency." },
                    { "an:resonance", "Filter resonance: high settings ring and whistle." },
                    { "an:drive", "Overdrive into the filter." },
                    { "an:filterEnvAmount", "How far the filter envelope moves the cutoff (negative inverts it)." },
                    { "an:keyTrack", "How much the cutoff follows the keyboard." },
                    { "an:fAttack", "Filter envelope attack time." },
                    { "an:fDecay", "Filter envelope decay time." },
                    { "an:fSustain", "Filter envelope sustain level." },
                    { "an:fRelease", "Filter envelope release time." },
                    { "an:aAttack", "Amplifier envelope attack time." },
                    { "an:aDecay", "Amplifier envelope decay time." },
                    { "an:aSustain", "Amplifier envelope sustain level." },
                    { "an:aRelease", "Amplifier envelope release time." },
                    { "an:miniDecayRelease", "MINI decay switch: when on, notes release with the decay time." },
                    { "an:glide", "Portamento time between notes." },
                    { "an:legato", "Envelopes only restart on detached notes." },
                    { "an:arpSoloist", "Pro Soloist-style voicing for the ARP model." },
                    { "an:voices", "Number of voices for the PROPHET model." },
                    { "an:unison", "Stacks every voice on one note." },
                    { "an:unisonDetune", "Spread of the stacked unison voices." },
                    { "an:pmFilterEnv", "Poly-Mod: amount of filter envelope sent to the switched destinations." },
                    { "an:pmOscB", "Poly-Mod: amount of oscillator B sent to the switched destinations." },
                    { "an:pmToFreq", "Poly-Mod destination: oscillator A frequency." },
                    { "an:pmToPW", "Poly-Mod destination: oscillator A pulse width." },
                    { "an:pmToFilter", "Poly-Mod destination: filter cutoff." },
                    { "an:slop", "Analog drift between voices: tuning and timing vary slightly." },
                    { "an:lfo1Rate", "LFO 1 speed." },
                    { "an:lfo1Shape", "LFO 1 waveform." },
                    { "an:lfo1Pitch", "LFO 1 vibrato depth, in semitones." },
                    { "an:lfo1Cutoff", "LFO 1 to filter cutoff." },
                    { "an:lfo2Rate", "LFO 2 speed." },
                    { "an:lfo2Shape", "LFO 2 waveform." },
                    { "an:lfo2Pitch", "LFO 2 to pitch, in semitones." },
                    { "an:lfo2Cutoff", "LFO 2 to filter cutoff." },
                    { "an:lfo2Amp", "LFO 2 tremolo depth." },
                    { "an:wheelLfo", "Mod wheel brings in LFO 1." },
                    { "an:wheelCutoff", "Mod wheel opens the filter." },
                    { "an:atVibrato", "Aftertouch adds vibrato." },
                    { "an:atCutoff", "Aftertouch opens the filter." },
                    { "an:velAmp", "How much velocity changes the volume." },
                    { "an:velCutoff", "How much velocity opens the filter." },
                    { "an:bendRange", "Pitch-bend range in semitones." },
                    { "an:age", "Age of the circuit: more wear and colour." },
                    { "an:level", "Output level of this engine." },

                    // EMS
                    { "ems:osc1Tune", "Oscillator 1 coarse tuning in semitones." },
                    { "ems:osc1Fine", "Oscillator 1 fine tuning in cents." },
                    { "ems:osc1Sine", "Oscillator 1 sine output." },
                    { "ems:osc1Saw", "Oscillator 1 sawtooth output." },
                    { "ems:osc2Tune", "Oscillator 2 coarse tuning in semitones." },
                    { "ems:osc2Fine", "Oscillator 2 fine tuning in cents." },
                    { "ems:osc2Square", "Oscillator 2 square output." },
                    { "ems:osc2Tri", "Oscillator 2 triangle output." },
                    { "ems:osc2Shape", "Oscillator 2 waveshape." },
                    { "ems:osc3KeyTrack", "Oscillator 3 follows the keyboard. Off makes it a free-running modulator." },
                    { "ems:osc3Tune", "Oscillator 3 tuning in semitones when it follows the keyboard." },
                    { "ems:osc3Rate", "Oscillator 3 frequency when free-running, from slow LFO to audio rate." },
                    { "ems:osc3Square", "Oscillator 3 square output." },
                    { "ems:osc3Tri", "Oscillator 3 triangle output." },
                    { "ems:noiseColour", "Noise colour, from dark to bright." },
                    { "ems:cutoff", "Diode filter frequency." },
                    { "ems:resonance", "Filter response: high settings ring and self-oscillate." },
                    { "ems:filterKeyTrack", "How much the filter follows the keyboard." },
                    { "ems:envAttack", "Trapezoid envelope attack time." },
                    { "ems:envOn", "Time the envelope holds at full level." },
                    { "ems:envDecay", "Envelope decay time." },
                    { "ems:envOff", "Time the envelope rests before it repeats." },
                    { "ems:envRepeat", "Loops the envelope continuously." },
                    { "ems:envVca", "How much the envelope shapes the output level." },
                    { "ems:reverbMix", "Spring reverb level." },
                    { "ems:reverbDecay", "Spring reverb decay." },
                    { "ems:reverbTone", "Spring reverb tone." },
                    { "ems:joyXcc", "MIDI controller that moves the joystick left and right (0 = none)." },
                    { "ems:joyYcc", "MIDI controller that moves the joystick up and down (0 = none)." },
                    { "ems:drift", "Oscillator drift." },
                    { "ems:level", "Output level of this engine." },
                    { "ems:seqOn", "Runs the step sequencer." },
                    { "ems:seqRun", "When the sequence runs: free, while the host plays, or while a key is held." },
                    { "ems:seqSteps", "Number of steps in the sequence." },
                    { "ems:seqRate", "Step length, synced to tempo." },
                    { "ems:seqGate", "Gate length of each step." },
                    { "ems:seqTranspose", "Played keys transpose the sequence." },
                    { "ems:seqFilterAmt", "How far the step filter values move the cutoff, in octaves." },

                    // Tapes
                    { "tp:voice", "Which tape set plays." },
                    { "tp:source", "Synthesised tape voices, or your own folder of WAV files." },
                    { "tp:velocity", "Velocity sensitivity (the original instrument had none)." },
                    { "tp:attack", "Extra attack time for softer starts." },
                    { "tp:release", "Release time after a key is let go." },
                    { "tp:tapeLimit", "Notes stop after eight seconds, like the end of a tape strip." },
                    { "tp:wow", "Slow pitch wobble of the capstan." },
                    { "tp:flutter", "Fast pitch flutter." },
                    { "tp:saturation", "Tape saturation." },
                    { "tp:hiss", "Tape hiss." },
                    { "tp:condition", "Wear of the tapes: dropouts and dullness." },
                    { "tp:speed", "Tape speed: pitch down or up." },
                    { "tp:tone", "Tone, from darker to brighter." },
                    { "tp:level", "Output level of this engine." },

                    // Combo Keys
                    { "ck:model", "Which instrument plays: LOWREY organ, SOLINA string ensemble or COMBO drawbar organ." },
                    { "ck:level", "Output level of this engine." },
                    { "ck:lwFlute", "Lowrey flute voice." },
                    { "ck:lwHarpsichord", "Lowrey harpsichord voice: a plucked, decaying tone." },
                    { "ck:lwVibraharp", "Lowrey vibraharp voice: a bell-like decaying tone." },
                    { "ck:lwGuitar", "Lowrey guitar voice." },
                    { "ck:lwMusicBox", "Lowrey music box voice." },
                    { "ck:lwVibratoDepth", "Lowrey vibrato depth." },
                    { "ck:lwVibratoRate", "Lowrey vibrato speed." },
                    { "ck:lwSustain", "How long Lowrey voices ring after release." },
                    { "ck:lwBrilliance", "Lowrey tone, from mellow to bright." },
                    { "ck:solViolin", "Solina violin register." },
                    { "ck:solViola", "Solina viola register." },
                    { "ck:solCello", "Solina cello register." },
                    { "ck:solBass", "Solina bass register." },
                    { "ck:solCrescendo", "Solina attack swell time." },
                    { "ck:solSustain", "Solina release time." },
                    { "ck:solEnsemble", "Depth of the triple-chorus ensemble." },
                    { "ck:solTone", "Solina tone, from darker to brighter." },
                    { "ck:percOn", "Percussion: a decaying harmonic at the start of each new chord." },
                    { "ck:percHarmonic", "Percussion pitch: second or third harmonic." },
                    { "ck:percDecay", "Percussion decay: fast or slow." },
                    { "ck:percSoft", "Softer percussion." },
                    { "ck:keyClick", "Key-contact click." },
                    { "ck:cmVibrato", "Organ vibrato depth." },
                    { "ck:cmDrive", "Organ overdrive." },

                    // Guitar
                    { "gt:pickup", "Pickup selector." },
                    { "gt:pickPosition", "Where the string is picked, from the bridge towards the neck." },
                    { "gt:pickBrightness", "Brightness of the pick attack." },
                    { "gt:sustain", "String sustain time." },
                    { "gt:damping", "String damping." },
                    { "gt:body", "Body resonance." },
                    { "gt:bloom", "Feedback bloom: held notes swell into feedback." },
                    { "gt:bloomTime", "How long the feedback takes to bloom." },
                    { "gt:bloomHarmonic", "The harmonic the feedback blooms into." },
                    { "gt:pickMode", "How overlapping notes are played: slid or picked again." },
                    { "gt:glide", "Slide time between overlapping notes." },
                    { "gt:bendRange", "Pitch-bend range in semitones." },
                    { "gt:vibratoRate", "Finger vibrato speed." },
                    { "gt:vibratoDepth", "Finger vibrato depth, in cents." },
                    { "gt:wheelVibrato", "Mod wheel adds finger vibrato." },
                    { "gt:aftertouchVibrato", "Aftertouch adds finger vibrato." },
                    { "gt:compressor", "Compressor pedal: evens out dynamics and adds sustain." },
                    { "gt:driveType", "Drive pedal type." },
                    { "gt:drive", "Drive pedal amount." },
                    { "gt:driveTone", "Drive pedal tone." },
                    { "gt:ampGain", "Amp preamp gain." },
                    { "gt:bass", "Amp bass." },
                    { "gt:middle", "Amp middle." },
                    { "gt:treble", "Amp treble." },
                    { "gt:presence", "Amp presence: upper-treble bite." },
                    { "gt:master", "Amp master volume: power-stage colour." },
                    { "gt:cabinet", "4x12 speaker cabinet." },
                    { "gt:echoSync", "Echo time synced to tempo, or free." },
                    { "gt:echoTime", "Echo time when free." },
                    { "gt:echoFeedback", "Number of echo repeats." },
                    { "gt:echoMix", "Echo level." },
                    { "gt:echoWow", "Tape wow and flutter on the echoes." },
                    { "gt:echoTone", "Echo tone, from darker to brighter." },
                    { "gt:reverbMix", "Reverb level." },
                    { "gt:reverbSize", "Reverb size." },
                    { "gt:level", "Output level of this engine." },

                    // Rhythm Box
                    { "rb:playMode", "Off, follow the host transport, or run free at the Free Tempo." },
                    { "rb:pattern", "Preset pattern, or User (the grid below)." },
                    { "rb:tempo", "Tempo in BPM when Pattern Play is Free." },
                    { "rb:swing", "Swing on the off-beat sixteenths." },
                    { "rb:length", "Pattern length in steps." },
                    { "rb:gatedSend", "Send to the built-in gated reverb." },
                    { "rb:gatedSize", "Gated reverb size." },
                    { "rb:gatedHold", "How long the gate stays open." },
                    { "rb:gatedRelease", "How fast the gate closes." },
                    { "rb:echoSend", "Send to the built-in echo." },
                    { "rb:echoSync", "Echo time, synced to tempo." },
                    { "rb:echoFeedback", "Number of echo repeats." },
                    { "rb:level", "Output level of this engine." },

                    // Effects
                    { "fx:phaser_mix", "Phaser level." },
                    { "fx:phaser_rate", "Phaser sweep speed." },
                    { "fx:phaser_depth", "Phaser sweep depth." },
                    { "fx:phaser_feedback", "Phaser resonance." },
                    { "fx:rotary_mix", "Rotary speaker level." },
                    { "fx:rotary_fast", "Fast (tremolo) or slow (chorale) rotor speed. The rotors ramp between them." },
                    { "fx:rotary_drive", "Valve drive of the rotary speaker amp." },
                    { "fx:rotary_balance", "Balance between the horn and the drum." },
                    { "fx:rotary_spread", "Stereo spread of the microphones." },
                    { "fx:chorus_mix", "Ensemble chorus level." },
                    { "fx:echo_mix", "Multi-head echo level." },
                    { "fx:echo_heads", "Which playback heads sound." },
                    { "fx:echo_sync", "Head spacing synced to tempo, or free." },
                    { "fx:echo_time", "Head spacing when free." },
                    { "fx:echo_swell", "Feedback: repeats build into a swell." },
                    { "fx:echo_tone", "Echo tone, from darker to brighter." },
                    { "fx:echo_wow", "Wow and flutter on the echoes." },
                    { "fx:spring_mix", "Spring reverb level." },
                    { "fx:spring_decay", "Spring reverb decay." },
                    { "fx:spring_tone", "Spring reverb tone." },
                    { "fx:hall_mix", "Hall reverb level." },
                    { "fx:hall_size", "Hall size." },
                    { "fx:hall_decay", "Hall decay time in seconds." },
                    { "fx:hall_damping", "High-frequency damping of the hall." },
                    { "fx:hall_predelay", "Delay before the hall starts, in seconds." },
                    { "fx:gated_mix", "Gated reverb level." },
                    { "fx:gated_size", "Gated reverb size." },
                    { "fx:gated_hold", "How long the gate stays open." },
                    { "fx:gated_release", "How fast the gate closes." },
                    { "fx:gated_threshold", "Level that opens the gate, in dB." },
                };
                return help;
            }

            juce::String lookUp (const juce::String& family, const juce::String& key)
            {
                const auto& help = table();
                if (const auto it = help.find (family + ":" + key); it != help.end())
                    return it->second;

                if (family == "fx" && key.endsWith ("_bypass"))
                    return "Switches this effect in or out (lit = in). Switching is click-free.";
                if (family == "ck" && key.startsWith ("drawbar"))
                    return "Drawbar: pull down for more of this footage (0 to 8).";
                if (family == "ems" && key.startsWith ("pin_"))
                    return "Patch pin: click to insert or remove, drag up or down to set the amount (negative inverts).";
                if (family == "ems" && key.startsWith ("stepOn"))
                    return "Plays this step.";
                if (family == "ems" && key.startsWith ("stepPitch"))
                    return "Pitch of this step, in semitones.";
                if (family == "ems" && key.startsWith ("stepFilter"))
                    return "Filter offset of this step (scaled by Seq > Filter).";
                if (family == "rb" && key.startsWith ("u_"))
                    return "Plays this voice on this step of the User pattern.";
                if (family == "rb" && key.endsWith ("_level"))
                    return "Level of this drum voice.";
                if (family == "rb" && key.endsWith ("_tune"))
                    return "Tuning of this drum voice.";
                if (family == "rb" && key.endsWith ("_decay"))
                    return "Decay of this drum voice: shorter or longer.";

                return {};
            }
        }

        juce::String forParameter (const juce::RangedAudioParameter& param, const juce::String& family, const juce::String& key)
        {
            const auto name = shortParameterName (param);
            const auto help = lookUp (family, key);
            return help.isEmpty() ? name : name + ": " + help;
        }
    }

    juce::String shortParameterName (const juce::RangedAudioParameter& param)
    {
        auto name = param.getName (128);

        if (name.startsWith ("Layer "))
            name = name.fromFirstOccurrenceOf (" ", false, false).fromFirstOccurrenceOf (" ", false, false);

        for (auto* engine : { "Analog ", "EMS ", "Tapes ", "Combo Keys ", "Guitar ", "Rhythm ", "FX " })
            if (name.startsWith (engine))
                return name.substring ((int) std::strlen (engine));

        return name;
    }

    namespace
    {
        juce::String formatValue (double v)
        {
            const double a = std::abs (v);
            if (a >= 1000.0)
                return juce::String (v / 1000.0, a >= 10000.0 ? 1 : 2) + "k";
            if (a >= 100.0)
                return juce::String (juce::roundToInt (v));
            if (a >= 10.0)
                return juce::String (v, 1);
            return juce::String (v, 2);
        }

        bool isStepped (const juce::RangedAudioParameter& p)
        {
            return dynamic_cast<const juce::AudioParameterChoice*> (&p) != nullptr
                || dynamic_cast<const juce::AudioParameterInt*> (&p) != nullptr
                || dynamic_cast<const juce::AudioParameterBool*> (&p) != nullptr;
        }

        void drawCaption (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Colour colour, float height = 11.5f)
        {
            g.setColour (colour);
            g.setFont (Fonts::label (height));
            g.drawFittedText (text, area, juce::Justification::centred, 1, 0.6f);
        }
    }

    //==============================================================================
    Knob::Knob (juce::AudioProcessorValueTreeState& state, juce::RangedAudioParameter& param, const juce::String& text,
                const juce::String& tooltip)
        : caption (text), stepped (isStepped (param))
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (slider);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, param.paramID, slider);
        slider.setDoubleClickReturnValue (true, param.convertFrom0to1 (param.getDefaultValue()));
        if (! stepped)
            slider.textFromValueFunction = formatValue;

        slider.setTooltip (tooltip + "\nDrag up or down to set, double-click to reset.");
        slider.addMouseListener (this, false);
        slider.onValueChange = [this] { if (stepped || showsValue()) repaint(); };
        slider.onDragStart = [this] { repaint(); };
        slider.onDragEnd = [this] { repaint(); };
    }

    Knob::~Knob()
    {
        slider.removeMouseListener (this);
    }

    bool Knob::showsValue() const
    {
        return hovering || slider.isMouseButtonDown();
    }

    void Knob::setCompact (bool shouldBeCompact)
    {
        compact = shouldBeCompact;
        resized();
        repaint();
    }

    void Knob::setValueColour (juce::Colour colour)
    {
        valueColour = colour;
        repaint();
    }

    void Knob::setCapColour (juce::Colour colour)
    {
        slider.getProperties().set (VintageLookAndFeel::capColourProperty, (juce::int64) colour.getARGB());
        slider.repaint();
    }

    void Knob::setValueFormatter (std::function<juce::String (double)> formatter)
    {
        slider.textFromValueFunction = std::move (formatter);
        repaint();
    }

    void Knob::mouseEnter (const juce::MouseEvent&)
    {
        hovering = true;
        repaint();
    }

    void Knob::mouseExit (const juce::MouseEvent&)
    {
        hovering = false;
        repaint();
    }

    void Knob::paint (juce::Graphics& g)
    {
        if (compact)
            return;

        const auto& theme = VintageLookAndFeel::themeOf (*this);
        auto text = getLocalBounds().removeFromBottom (lineHeight * 2);
        drawCaption (g, caption, text.removeFromTop (lineHeight), theme.text);

        if (stepped || showsValue())
            drawCaption (g, slider.getTextFromValue (slider.getValue()), text, valueColour.value_or (theme.accent).withAlpha (showsValue() ? 1.0f : 0.8f), 11.0f);
    }

    void Knob::resized()
    {
        auto area = getLocalBounds();
        if (! compact)
            area.removeFromBottom (lineHeight * 2);
        slider.setBounds (area);
    }

    //==============================================================================
    ParamSwitch::ParamSwitch (juce::RangedAudioParameter& param, const juce::String& text, const juce::String& tooltip, bool invert)
        : caption (text), inverted (invert),
          attachment (param, [this] (float v) { value = v; repaint(); }, nullptr)
    {
        setTooltip (tooltip + "\nClick to switch.");
        attachment.sendInitialUpdate();
    }

    bool ParamSwitch::isOn() const noexcept
    {
        return (value >= 0.5f) != inverted;
    }

    void ParamSwitch::mouseDown (const juce::MouseEvent& e)
    {
        if (e.mods.isPopupMenu())
            return;

        const bool nowOn = ! isOn();
        attachment.setValueAsCompleteGesture (nowOn != inverted ? 1.0f : 0.0f);
    }

    void ParamSwitch::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);
        const auto s = style.value_or (t.toggle);
        const bool on = isOn();
        const bool hover = isMouseOver (true);
        auto area = getLocalBounds().toFloat();

        const bool captionBelow = showCaption && caption.isNotEmpty() && s != SwitchStyle::Tab && s != SwitchStyle::Pad;
        juce::Rectangle<float> captionArea;
        if (captionBelow)
            captionArea = area.removeFromBottom ((float) Knob::lineHeight * 2.0f);

        switch (s)
        {
            case SwitchStyle::Lamp:
            {
                const auto body = area.withSizeKeepingCentre (juce::jmin (area.getWidth() - 4.0f, 40.0f), juce::jmin (area.getHeight() - 2.0f, 26.0f));
                g.setGradientFill (juce::ColourGradient::vertical (t.control.brighter (hover ? 0.3f : 0.15f), body.getY(), t.control.darker (0.3f), body.getBottom()));
                g.fillRoundedRectangle (body, 3.0f);
                g.setColour (t.sectionLine);
                g.drawRoundedRectangle (body, 3.0f, 1.0f);
                const float d = juce::jmin (10.0f, body.getHeight() * 0.55f);
                Art::lamp (g, juce::Rectangle<float> (d, d).withCentre (body.getCentre()), t.lamp, on);
                break;
            }

            case SwitchStyle::Rocker:
            {
                const auto housing = area.withSizeKeepingCentre (juce::jmin (area.getWidth() - 4.0f, 22.0f), juce::jmin (area.getHeight() - 2.0f, 36.0f));
                g.setColour (juce::Colour (0xff0e0e0e));
                g.fillRoundedRectangle (housing, 3.0f);
                auto inner = housing.reduced (2.5f);
                auto top = inner.removeFromTop (inner.getHeight() * 0.5f);
                auto& raised = on ? inner : top;
                auto& pressed = on ? top : inner;
                g.setGradientFill (juce::ColourGradient::vertical (t.control.brighter (0.45f), raised.getY(), t.control.darker (0.1f), raised.getBottom()));
                g.fillRect (raised);
                g.setColour (t.control.darker (0.5f));
                g.fillRect (pressed);
                const auto mark = juce::Rectangle<float> (top.getWidth() * 0.4f, 3.0f).withCentre (top.getCentre());
                g.setColour (on ? t.lamp : t.controlText.withAlpha (0.3f));
                g.fillRoundedRectangle (mark, 1.5f);
                if (hover)
                {
                    g.setColour (t.accent.withAlpha (0.6f));
                    g.drawRoundedRectangle (housing, 3.0f, 1.0f);
                }
                break;
            }

            case SwitchStyle::Tab:
            {
                auto body = area.reduced (2.0f);
                const auto colour = tabColour.value_or (t.control);
                if (! on)
                    body = body.withTrimmedBottom (3.0f);
                else
                    body = body.withTrimmedTop (3.0f);

                g.setColour (juce::Colours::black.withAlpha (on ? 0.2f : 0.45f));
                g.fillRoundedRectangle (body.translated (0.0f, on ? 1.0f : 3.0f), 4.0f);
                const auto fill = on ? colour.brighter (0.1f) : colour.darker (0.35f);
                g.setGradientFill (juce::ColourGradient::vertical (fill.brighter (0.2f), body.getY(), fill.darker (0.2f), body.getBottom()));
                g.fillRoundedRectangle (body, 4.0f);
                g.setColour (on ? t.lamp : juce::Colours::black.withAlpha (0.4f));
                g.drawRoundedRectangle (body, 4.0f, on ? 1.6f : 1.0f);
                if (hover)
                {
                    g.setColour (t.accent.withAlpha (0.5f));
                    g.drawRoundedRectangle (body.expanded (1.0f), 5.0f, 1.0f);
                }
                g.setColour (fill.contrasting (0.8f));
                g.setFont (Fonts::engraved (11.0f));
                g.drawFittedText (caption.toUpperCase(), body.reduced (3.0f).toNearestInt(), juce::Justification::centred, 3, 0.7f);
                break;
            }

            case SwitchStyle::Footswitch:
            {
                const float d = juce::jmin (area.getWidth(), area.getHeight() - 14.0f) * 0.7f;
                const auto led = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ area.getCentreX(), area.getY() + 6.0f });
                Art::lamp (g, led, t.lamp, on);
                const auto c = juce::Point<float> (area.getCentreX(), area.getY() + 14.0f + d * 0.5f);
                const auto outer = juce::Rectangle<float> (d, d).withCentre (c);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f2f2), outer.getX(), outer.getY(), juce::Colour (0xff6a6a6e), outer.getRight(), outer.getBottom(), false));
                g.fillEllipse (outer);
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawEllipse (outer, 1.0f);
                const auto inner = outer.reduced (d * 0.2f);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9a9aa0), inner.getX(), inner.getY(), juce::Colour (0xffe8e8ea), inner.getRight(), inner.getBottom(), false));
                g.fillEllipse (inner);
                if (hover)
                {
                    g.setColour (t.accent.withAlpha (0.6f));
                    g.drawEllipse (outer.expanded (1.5f), 1.2f);
                }
                break;
            }

            case SwitchStyle::Pad:
            default:
            {
                const auto body = area.reduced (2.0f);
                const auto base = tabColour.value_or (t.control);
                if (on)
                {
                    g.setGradientFill (juce::ColourGradient (t.lamp.brighter (0.5f), body.getCentreX(), body.getCentreY(), t.lamp.darker (0.2f),
                                                             body.getRight(), body.getBottom(), true));
                }
                else
                {
                    g.setGradientFill (juce::ColourGradient::vertical (base.brighter (0.12f), body.getY(), base.darker (0.25f), body.getBottom()));
                }
                g.fillRoundedRectangle (body, 3.0f);
                g.setColour (hover ? t.accent : juce::Colours::black.withAlpha (0.5f));
                g.drawRoundedRectangle (body, 3.0f, 1.0f);
                break;
            }
        }

        if (captionBelow)
        {
            auto line = captionArea.toNearestInt();
            drawCaption (g, caption, line.removeFromTop (Knob::lineHeight), t.text);
        }
    }

    //==============================================================================
    ChoiceButtons::ChoiceButtons (juce::RangedAudioParameter& param, juce::StringArray names, int cols, const juce::String& tooltip, Look lk)
        : labels (std::move (names)), baseTooltip (tooltip), columns (juce::jmax (1, cols)), look (lk),
          attachment (param, [this] (float v)
          {
              selected = juce::roundToInt (v);
              repaint();
              if (onChange != nullptr)
                  onChange (selected);
          }, nullptr)
    {
        if (labels.isEmpty())
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (&param))
                labels = choice->choices;

        attachment.sendInitialUpdate();
    }

    juce::String ChoiceButtons::getTooltip()
    {
        return baseTooltip + "\nClick to choose.";
    }

    juce::Rectangle<float> ChoiceButtons::cellBounds (int index) const
    {
        const int count = juce::jmax (1, labels.size());
        const int rows = (count + columns - 1) / columns;
        const float w = (float) getWidth() / (float) juce::jmin (columns, count);
        const float h = (float) getHeight() / (float) rows;
        return { (float) (index % columns) * w, (float) (index / columns) * h, w, h };
    }

    int ChoiceButtons::indexAt (juce::Point<float> p) const
    {
        for (int i = 0; i < labels.size(); ++i)
            if (cellBounds (i).contains (p))
                return i;
        return -1;
    }

    void ChoiceButtons::mouseDown (const juce::MouseEvent& e)
    {
        const int index = indexAt (e.position);
        if (index >= 0 && ! e.mods.isPopupMenu())
            attachment.setValueAsCompleteGesture ((float) index);
    }

    void ChoiceButtons::mouseMove (const juce::MouseEvent& e)
    {
        const int index = indexAt (e.position);
        if (index != hovered)
        {
            hovered = index;
            repaint();
        }
    }

    void ChoiceButtons::mouseExit (const juce::MouseEvent&)
    {
        hovered = -1;
        repaint();
    }

    void ChoiceButtons::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);

        if (look == Look::FolderTabs)
        {
            const float baseline = (float) getHeight() - 1.0f;
            for (int i = 0; i < labels.size(); ++i)
            {
                const auto cell = cellBounds (i).reduced (1.0f, 0.0f);
                const bool isSelected = i == selected;
                const float top = cell.getY() + (isSelected ? 1.0f : 5.0f);
                const float slant = juce::jmin (10.0f, cell.getWidth() * 0.12f);

                juce::Path tab;
                tab.startNewSubPath (cell.getX(), baseline);
                tab.lineTo (cell.getX() + slant, top);
                tab.lineTo (cell.getRight() - slant, top);
                tab.lineTo (cell.getRight(), baseline);

                const auto fill = isSelected ? t.face : t.control.withAlpha (i == hovered ? 0.85f : 0.65f);
                g.setColour (fill);
                g.fillPath (tab);
                g.setColour (t.sectionLine);
                g.strokePath (tab, juce::PathStrokeType (1.0f));

                g.setColour (isSelected ? t.text : t.controlText);
                g.setFont (Fonts::display (isSelected ? 16.0f : 14.0f, true));
                g.drawFittedText (labels[i], juce::Rectangle<float> (cell.getX() + slant, top, cell.getWidth() - slant * 2.0f, baseline - top).toNearestInt(),
                                  juce::Justification::centred, 2, 0.6f);
            }

            // Rule under the unselected tabs.
            g.setColour (t.sectionLine);
            const auto sel = cellBounds (selected);
            g.drawLine (0.0f, baseline, sel.getX() + 1.0f, baseline, 1.0f);
            g.drawLine (sel.getRight() - 1.0f, baseline, (float) getWidth(), baseline, 1.0f);
            return;
        }

        for (int i = 0; i < labels.size(); ++i)
        {
            const auto cell = cellBounds (i).reduced (1.5f);
            const bool isSelected = i == selected;
            auto fill = isSelected ? t.accent : t.control;
            if (i == hovered && ! isSelected)
                fill = fill.brighter (0.2f);

            g.setGradientFill (juce::ColourGradient::vertical (fill.brighter (0.15f), cell.getY(), fill.darker (0.25f), cell.getBottom()));
            g.fillRoundedRectangle (cell, 3.0f);
            g.setColour (t.sectionLine);
            g.drawRoundedRectangle (cell, 3.0f, 1.0f);

            g.setColour (isSelected ? t.accent.contrasting (1.0f) : t.controlText);
            g.setFont (Fonts::label (juce::jmin (13.0f, cell.getHeight() * 0.55f), isSelected));
            g.drawFittedText (labels[i], cell.reduced (2.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
    }

    //==============================================================================
    AmountToggle::AmountToggle (juce::RangedAudioParameter& p, float defaultOnValue, Painter paintFunction,
                                std::function<juce::String (float)> describeFunction)
        : param (p), painter (std::move (paintFunction)), describe (std::move (describeFunction)), remembered (defaultOnValue),
          attachment (p, [this] (float v) { valueChanged (v); }, nullptr)
    {
        attachment.sendInitialUpdate();
    }

    void AmountToggle::valueChanged (float v)
    {
        value = v;
        if (isOn())
            remembered = v;
        if (describe != nullptr)
            setTooltip (describe (v));
        repaint();
        if (onChange != nullptr)
            onChange (v);
    }

    void AmountToggle::paint (juce::Graphics& g)
    {
        if (painter != nullptr)
            painter (g, getLocalBounds().toFloat(), value, hovering);
    }

    void AmountToggle::mouseDown (const juce::MouseEvent&)
    {
        dragStartValue = value;
        dragging = false;
    }

    void AmountToggle::mouseDrag (const juce::MouseEvent& e)
    {
        if (! dragging && e.getDistanceFromDragStart() > 3)
        {
            dragging = true;
            attachment.beginGesture();
        }

        if (dragging)
        {
            const auto range = param.getNormalisableRange();
            const float span = range.end - range.start;
            const float v = juce::jlimit (range.start, range.end, dragStartValue - (float) e.getDistanceFromDragStartY() / 150.0f * span);
            attachment.setValueAsPartOfGesture (v);
        }
    }

    void AmountToggle::mouseUp (const juce::MouseEvent& e)
    {
        if (dragging)
        {
            attachment.endGesture();
            dragging = false;
            return;
        }

        if (e.mods.isPopupMenu())
            return;

        attachment.setValueAsCompleteGesture (isOn() ? 0.0f : remembered);
    }

    //==============================================================================
    Drawbar::Drawbar (juce::RangedAudioParameter& param, const juce::String& foot, juce::Colour handleColour, const juce::String& tooltip)
        : footage (foot), handle (handleColour),
          attachment (param, [this] (float v) { value = v; repaint(); }, nullptr)
    {
        setTooltip (tooltip + "\nDrag down to pull the drawbar out, double-click to push it in.");
        attachment.sendInitialUpdate();
    }

    juce::Rectangle<float> Drawbar::slotBounds() const
    {
        auto r = getLocalBounds().toFloat();
        r.removeFromTop (18.0f);
        const float w = juce::jmin (r.getWidth() - 6.0f, 26.0f);
        return r.withSizeKeepingCentre (w, r.getHeight() - 4.0f);
    }

    int Drawbar::valueAt (float y) const
    {
        const auto slot = slotBounds();
        constexpr float handleHeight = 22.0f;
        const float travel = juce::jmax (1.0f, slot.getHeight() - handleHeight);
        return juce::jlimit (0, 8, juce::roundToInt ((y - slot.getY() - handleHeight * 0.5f) / travel * 8.0f));
    }

    void Drawbar::mouseDown (const juce::MouseEvent& e)
    {
        attachment.beginGesture();
        attachment.setValueAsPartOfGesture ((float) valueAt (e.position.y));
    }

    void Drawbar::mouseDrag (const juce::MouseEvent& e)
    {
        attachment.setValueAsPartOfGesture ((float) valueAt (e.position.y));
    }

    void Drawbar::mouseUp (const juce::MouseEvent&)
    {
        attachment.endGesture();
    }

    void Drawbar::mouseDoubleClick (const juce::MouseEvent&)
    {
        attachment.setValueAsCompleteGesture (0.0f);
    }

    void Drawbar::paint (juce::Graphics& g)
    {
        const auto& t = VintageLookAndFeel::themeOf (*this);
        constexpr float handleHeight = 22.0f;

        g.setColour (t.text);
        g.setFont (Fonts::label (11.0f, true));
        g.drawFittedText (footage, getLocalBounds().removeFromTop (16), juce::Justification::centred, 1, 0.6f);

        const auto slot = slotBounds();
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (slot, 3.0f);

        const float travel = slot.getHeight() - handleHeight;
        const float length = travel * juce::jlimit (0.0f, 8.0f, value) / 8.0f;

        // Stem with its numbers.
        const auto stem = juce::Rectangle<float> (slot.getX() + slot.getWidth() * 0.22f, slot.getY(), slot.getWidth() * 0.56f, length);
        g.setGradientFill (juce::ColourGradient::horizontal (juce::Colour (0xffbdbdbd), stem.getX(), juce::Colour (0xff6e6e6e), stem.getRight()));
        g.fillRect (stem);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.setFont (Fonts::label (9.0f, true));
        const int shown = juce::roundToInt (value);
        for (int k = 1; k <= shown; ++k)
        {
            const float y = slot.getY() + travel * (float) k / 8.0f - 9.0f;
            g.drawText (juce::String (k), juce::Rectangle<float> (stem.getX(), y, stem.getWidth(), 9.0f), juce::Justification::centred);
        }

        // Plate the bar comes out of.
        g.setColour (t.sectionLine);
        g.fillRect (slot.withHeight (3.0f).expanded (3.0f, 0.0f));

        // Handle.
        const auto h = juce::Rectangle<float> (slot.getX(), slot.getY() + length, slot.getWidth(), handleHeight);
        g.setGradientFill (juce::ColourGradient::vertical (handle.brighter (0.3f), h.getY(), handle.darker (0.3f), h.getBottom()));
        g.fillRoundedRectangle (h, 3.0f);
        g.setColour (handle.getPerceivedBrightness() > 0.5f ? juce::Colours::black.withAlpha (0.5f) : juce::Colours::white.withAlpha (0.4f));
        g.drawRoundedRectangle (h, 3.0f, 1.0f);
        for (int k = 1; k <= 3; ++k)
            g.drawHorizontalLine ((int) (h.getY() + h.getHeight() * (float) k / 4.0f), h.getX() + 4.0f, h.getRight() - 4.0f);

        if (isMouseOver())
        {
            g.setColour (t.accent.withAlpha (0.6f));
            g.drawRoundedRectangle (h.expanded (1.5f), 4.0f, 1.0f);
        }
    }

    //==============================================================================
    Section::Section (const juce::String& t, int cols) : title (t), columns (juce::jmax (1, cols)) {}

    void Section::add (juce::Component* c)
    {
        items.push_back (c);
        if (c != nullptr)
            addAndMakeVisible (*c);
    }

    void Section::setHeaderControl (juce::Component* c)
    {
        headerControl = c;
        if (c != nullptr)
            addAndMakeVisible (*c);
        resized();
    }

    int Section::getRows() const noexcept
    {
        return juce::jmax (1, ((int) items.size() + columns - 1) / columns);
    }

    juce::Rectangle<int> Section::getContentBounds() const
    {
        return getLocalBounds().withTrimmedTop (titleHeight).reduced (padding, 0).withTrimmedBottom (padding);
    }

    void Section::paint (juce::Graphics& g)
    {
        if (background != nullptr)
            background (g, getLocalBounds().toFloat());
        else
            Art::sectionFrame (g, getLocalBounds().toFloat().reduced (1.0f), title, VintageLookAndFeel::themeOf (*this));
    }

    void Section::resized()
    {
        if (headerControl != nullptr)
            headerControl->setBounds (getWidth() - 36, 2, 28, 18);

        const auto content = getContentBounds();
        if (customLayout != nullptr)
        {
            customLayout (content);
            return;
        }

        const int rows = getRows();
        const float cw = (float) content.getWidth() / (float) columns;
        const float ch = (float) content.getHeight() / (float) rows;

        for (size_t i = 0; i < items.size(); ++i)
        {
            if (items[i] == nullptr)
                continue;

            const int col = (int) i % columns, row = (int) i / columns;
            items[i]->setBounds (juce::Rectangle<float> ((float) content.getX() + cw * (float) col, (float) content.getY() + ch * (float) row, cw, ch)
                                     .toNearestInt());
        }
    }
}

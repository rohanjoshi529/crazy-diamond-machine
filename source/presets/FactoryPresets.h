#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <utility>
#include <vector>

namespace CrazyDiamondMachine::Presets
{
    /** EngineRegistry indices (append-only, so these never change). */
    enum EngineIndex { SineTest = 0, Analog = 1, Ems = 2, Tapes = 3, ComboKeys = 4, Guitar = 5, RhythmBox = 6 };

    /**
        Collects the parameter values of a factory preset, by full parameter ID, in real
        (not normalised) units. Every parameter a preset does not set goes back to its default
        when the preset loads, so presets never inherit leftovers from the previous sound.
    */
    struct Builder
    {
        std::map<juce::String, float> values;

        Builder& set (const juce::String& id, float value) { values[id] = value; return *this; }
        Builder& set (const std::vector<std::pair<juce::String, float>>& list)
        {
            for (const auto& [id, value] : list)
                values[id] = value;
            return *this;
        }

        /** Turns a layer on with an engine, level (dB), pan and key range. */
        Builder& layer (int layerIndex, EngineIndex engine, float volumeDb = 0.0f, float pan = 0.0f, int keyLow = 0, int keyHigh = 127);

        Builder& master (float db) { return set ("master_volume", db); }
        Builder& an (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "an_" + key, value); }
        Builder& ems (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "ems_" + key, value); }
        Builder& emsPin (int layerIndex, const char* source, const char* destination, float value)
        {
            return set (prefix (layerIndex) + "ems_pin_" + source + "_" + destination, value);
        }
        Builder& tp (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "tp_" + key, value); }
        Builder& ck (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "ck_" + key, value); }
        Builder& gt (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "gt_" + key, value); }
        Builder& rb (int layerIndex, const char* key, float value) { return set (prefix (layerIndex) + "rb_" + key, value); }
        Builder& fx (const char* key, float value) { return set (juce::String ("fx_") + key, value); }

        static juce::String prefix (int layerIndex) { return "layer" + juce::String (layerIndex + 1) + "_"; }
    };

    struct FactoryPreset
    {
        const char* name;
        const char* category;
        const char* description;  // the intended sound, shown in the preset bar
        void (*build) (Builder&);
    };

    /** All factory presets, grouped by category in browsing order. */
    const std::vector<FactoryPreset>& getFactoryPresets();

    /** Factory categories, in browsing order. */
    juce::StringArray getFactoryCategories();

    /** The values of one factory preset. */
    std::map<juce::String, float> buildFactoryPreset (const FactoryPreset& preset);
}

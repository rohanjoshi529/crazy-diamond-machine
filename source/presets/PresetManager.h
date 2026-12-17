#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace CrazyDiamondMachine
{
    /**
        Factory and user presets. Message thread only.

        A user preset is an XML file (<CrazyDiamondPreset name category description> holding the
        plugin's saved state) in the user preset folder; any such file can also be loaded from
        elsewhere. Loading sets every parameter (unset ones back to their defaults) as host-visible
        changes, then restores state properties such as the Tapes sample folders.
    */
    class PresetManager
    {
    public:
        static constexpr const char* userCategory = "User";
        static constexpr const char* fileExtension = ".xml";
        static constexpr const char* rootTag = "CrazyDiamondPreset";
        static const juce::Identifier presetNameProperty; // in the plugin state: the loaded preset's name

        struct Entry
        {
            juce::String name, category, description;
            int factoryIndex = -1;   // >= 0: factory preset; -1: user file
            juce::File file;
        };

        /** onStateRestored is called after a preset load (e.g. to reload Tapes sample folders). */
        PresetManager (juce::AudioProcessorValueTreeState& state,
                       std::function<void()> onStateRestored,
                       juce::File userFolder = getDefaultUserFolder());

        static juce::File getDefaultUserFolder();
        juce::File getUserFolder() const { return userFolder; }

        /** Re-reads the user preset folder. */
        void rescan();

        const std::vector<Entry>& getEntries() const noexcept { return entries; }

        /** Factory categories, then "User" if there are user presets. */
        juce::StringArray getCategories() const;

        /** Indices into getEntries() of one category (empty category or "All" = every preset). */
        std::vector<int> getEntriesIn (const juce::String& category) const;

        bool load (int entryIndex);
        bool loadFile (const juce::File& file);

        /** Loads the next / previous preset within the category (wrapping). Returns the entry index or -1. */
        int next (const juce::String& category = {});
        int previous (const juce::String& category = {});

        /** Writes the current state as a user preset; returns the file (or {} on failure). */
        juce::File save (const juce::String& name, const juce::String& description = {});

        /** The entry matching the state's preset name, or -1 (e.g. after edits are saved elsewhere). */
        int getCurrentIndex() const;
        juce::String getCurrentName() const;

        /** Called after every successful load or save. */
        std::function<void()> onChange;

        /**
            Optional: receives each preset load as a function to run, so the processor can fade the
            audio out first and run it a few milliseconds later (on the message thread). Unset, a
            load applies at once.
        */
        std::function<void (std::function<void()> applyLoad)> applyGate;

    private:
        void apply (const std::map<juce::String, float>& values, const juce::ValueTree* savedState, const juce::String& name);
        void applyNow (const std::map<juce::String, float>& values, const juce::ValueTree* savedState, const juce::String& name);
        int step (const juce::String& category, int direction);

        juce::AudioProcessorValueTreeState& apvts;
        std::function<void()> stateRestored;
        juce::File userFolder;
        std::vector<Entry> entries;
    };
}

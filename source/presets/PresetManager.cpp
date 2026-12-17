#include "PresetManager.h"
#include "FactoryPresets.h"
#include <algorithm>

#ifndef JucePlugin_VersionString
 #define JucePlugin_VersionString "dev" // the unit tests are not a plugin build
#endif

namespace CrazyDiamondMachine
{
    const juce::Identifier PresetManager::presetNameProperty { "preset_name" };

    namespace
    {
        bool isFolderProperty (const juce::Identifier& name)
        {
            return name.toString().endsWith ("_tapes_folder");
        }
    }

    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state, std::function<void()> onStateRestored, juce::File folder)
        : apvts (state), stateRestored (std::move (onStateRestored)), userFolder (std::move (folder))
    {
        rescan();
    }

    juce::File PresetManager::getDefaultUserFolder()
    {
        auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        base = base.getChildFile ("Application Support"); // ~/Library/Application Support
       #endif
        return base.getChildFile ("Crazy Diamond Machine")
                   .getChildFile ("Presets");
    }

    void PresetManager::rescan()
    {
        entries.clear();

        const auto& factory = Presets::getFactoryPresets();
        for (int i = 0; i < (int) factory.size(); ++i)
            entries.push_back ({ factory[(size_t) i].name, factory[(size_t) i].category, factory[(size_t) i].description, i, {} });

        if (! userFolder.isDirectory())
            return;

        std::vector<Entry> user;
        for (const auto& file : userFolder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + fileExtension))
        {
            if (auto xml = juce::XmlDocument::parse (file); xml != nullptr && xml->hasTagName (rootTag))
                user.push_back ({ xml->getStringAttribute ("name", file.getFileNameWithoutExtension()), userCategory,
                                  xml->getStringAttribute ("description"), -1, file });
        }

        std::sort (user.begin(), user.end(), [] (const Entry& a, const Entry& b) { return a.name.compareNatural (b.name) < 0; });
        entries.insert (entries.end(), user.begin(), user.end());
    }

    juce::StringArray PresetManager::getCategories() const
    {
        auto categories = Presets::getFactoryCategories();
        for (const auto& e : entries)
            if (e.factoryIndex < 0)
            {
                categories.add (userCategory);
                break;
            }
        return categories;
    }

    std::vector<int> PresetManager::getEntriesIn (const juce::String& category) const
    {
        std::vector<int> result;
        for (int i = 0; i < (int) entries.size(); ++i)
            if (category.isEmpty() || category == "All" || entries[(size_t) i].category == category)
                result.push_back (i);
        return result;
    }

    void PresetManager::apply (const std::map<juce::String, float>& values, const juce::ValueTree* savedState, const juce::String& name)
    {
        if (applyGate != nullptr)
        {
            const auto saved = savedState != nullptr ? std::optional<juce::ValueTree> (savedState->createCopy()) : std::nullopt;
            applyGate ([this, values, saved, name] { applyNow (values, saved.has_value() ? &*saved : nullptr, name); });
            return;
        }

        applyNow (values, savedState, name);
    }

    void PresetManager::applyNow (const std::map<juce::String, float>& values, const juce::ValueTree* savedState, const juce::String& name)
    {
        for (auto* p : apvts.processor.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (p);
            if (param == nullptr)
                continue;

            const auto found = values.find (param->getParameterID());
            const float normalised = found != values.end()
                                         ? param->convertTo0to1 (param->getNormalisableRange().snapToLegalValue (found->second))
                                         : param->getDefaultValue();

            if (std::abs (param->getValue() - normalised) > 1.0e-6f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (normalised);
                param->endChangeGesture();
            }
        }

        // State properties: the Tapes sample folders come from the preset (factory: none).
        auto& state = apvts.state;
        for (int i = state.getNumProperties(); --i >= 0;)
            if (isFolderProperty (state.getPropertyName (i)))
                state.removeProperty (state.getPropertyName (i), nullptr);

        if (savedState != nullptr)
            for (int i = 0; i < savedState->getNumProperties(); ++i)
                if (isFolderProperty (savedState->getPropertyName (i)))
                    state.setProperty (savedState->getPropertyName (i), savedState->getProperty (savedState->getPropertyName (i)), nullptr);

        state.setProperty (presetNameProperty, name, nullptr);

        if (stateRestored)
            stateRestored();
        if (onChange)
            onChange();
    }

    bool PresetManager::load (int entryIndex)
    {
        if (entryIndex < 0 || entryIndex >= (int) entries.size())
            return false;

        const auto& entry = entries[(size_t) entryIndex];
        if (entry.factoryIndex >= 0)
        {
            const auto& preset = Presets::getFactoryPresets()[(size_t) entry.factoryIndex];
            apply (Presets::buildFactoryPreset (preset), nullptr, preset.name);
            return true;
        }

        return loadFile (entry.file);
    }

    bool PresetManager::loadFile (const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr)
            return false;

        // A preset file wraps the plugin state; a bare state XML is accepted too.
        const juce::XmlElement* stateXml = xml->hasTagName (rootTag) ? xml->getChildByName (apvts.state.getType())
                                                                      : (xml->hasTagName (apvts.state.getType()) ? xml.get() : nullptr);
        if (stateXml == nullptr)
            return false;

        const auto saved = juce::ValueTree::fromXml (*stateXml);
        std::map<juce::String, float> values;
        for (const auto& child : saved)
            if (child.hasType ("PARAM") && child.hasProperty ("id"))
                values[child["id"].toString()] = (float) (double) child["value"];

        const auto name = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
        apply (values, &saved, name);
        return true;
    }

    int PresetManager::step (const juce::String& category, int direction)
    {
        const auto list = getEntriesIn (category);
        if (list.empty())
            return -1;

        const int current = getCurrentIndex();
        const auto it = std::find (list.begin(), list.end(), current);

        int position = 0;
        if (it != list.end())
            position = ((int) (it - list.begin()) + direction + (int) list.size()) % (int) list.size();
        else if (direction < 0)
            position = (int) list.size() - 1;

        const int index = list[(size_t) position];
        return load (index) ? index : -1;
    }

    int PresetManager::next (const juce::String& category) { return step (category, +1); }
    int PresetManager::previous (const juce::String& category) { return step (category, -1); }

    juce::File PresetManager::save (const juce::String& name, const juce::String& description)
    {
        const auto cleanName = name.trim();
        if (cleanName.isEmpty())
            return {};

        if (! userFolder.createDirectory())
            return {};

        apvts.state.setProperty (presetNameProperty, cleanName, nullptr);
        auto state = apvts.copyState();
        auto stateXml = state.createXml();
        if (stateXml == nullptr)
            return {};

        juce::XmlElement root (rootTag);
        root.setAttribute ("name", cleanName);
        root.setAttribute ("category", userCategory);
        root.setAttribute ("description", description);
        root.setAttribute ("pluginVersion", JucePlugin_VersionString);
        root.addChildElement (stateXml.release());

        const auto file = userFolder.getChildFile (juce::File::createLegalFileName (cleanName) + fileExtension);
        if (! root.writeTo (file))
            return {};

        rescan();
        if (onChange)
            onChange();
        return file;
    }

    juce::String PresetManager::getCurrentName() const
    {
        return apvts.state.getProperty (presetNameProperty).toString();
    }

    int PresetManager::getCurrentIndex() const
    {
        const auto name = getCurrentName();
        if (name.isEmpty())
            return -1;

        // A user preset with a factory preset's name: prefer the user file (it was saved last).
        int found = -1;
        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(size_t) i].name == name)
                found = i;
        return found;
    }
}

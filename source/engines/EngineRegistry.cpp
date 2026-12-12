#include "EngineRegistry.h"
#include "SineEngine.h"
#include "AnalogEngine.h"
#include "EmsEngine.h"
#include "TapesEngine.h"
#include "ComboKeysEngine.h"
#include "GuitarEngine.h"

namespace CrazyDiamondMachine::EngineRegistry
{
    juce::StringArray getEngineNames()
    {
        // Append only. Index == stored parameter value.
        return { "Sine Test", "Analog", "EMS", "Tapes", "Combo Keys", "Guitar" };
    }

    int getNumEngines()
    {
        return getEngineNames().size();
    }

    std::unique_ptr<Engine> createEngine (int index)
    {
        switch (index)
        {
            case 1:  return std::make_unique<AnalogEngine>();
            case 2:  return std::make_unique<EmsEngine>();
            case 3:  return std::make_unique<TapesEngine>();
            case 4:  return std::make_unique<ComboKeysEngine>();
            case 5:  return std::make_unique<GuitarEngine>();
            case 0:
            default: return std::make_unique<SineEngine>();
        }
    }

    void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        AnalogEngine::addParameters (layout, layerIndex);
        EmsEngine::addParameters (layout, layerIndex);
        TapesEngine::addParameters (layout, layerIndex);
        ComboKeysEngine::addParameters (layout, layerIndex);
        GuitarEngine::addParameters (layout, layerIndex);
    }
}

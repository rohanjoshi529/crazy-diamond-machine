#include "EngineRegistry.h"
#include "SineEngine.h"
#include "AnalogEngine.h"
#include "EmsEngine.h"

namespace CrazyDiamondMachine::EngineRegistry
{
    juce::StringArray getEngineNames()
    {
        // Append only. Index == stored parameter value.
        return { "Sine Test", "Analog", "EMS" };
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
            case 0:
            default: return std::make_unique<SineEngine>();
        }
    }

    void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int layerIndex)
    {
        AnalogEngine::addParameters (layout, layerIndex);
        EmsEngine::addParameters (layout, layerIndex);
    }
}

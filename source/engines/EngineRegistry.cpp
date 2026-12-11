#include "EngineRegistry.h"
#include "SineEngine.h"

namespace CrazyDiamondMachine::EngineRegistry
{
    juce::StringArray getEngineNames()
    {
        // Append only. Index == stored parameter value.
        return { "Sine Test" };
    }

    int getNumEngines()
    {
        return getEngineNames().size();
    }

    std::unique_ptr<Engine> createEngine (int index)
    {
        switch (index)
        {
            case 0:
            default:
                return std::make_unique<SineEngine>();
        }
    }
}

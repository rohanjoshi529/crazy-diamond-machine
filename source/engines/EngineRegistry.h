#pragma once

#include "Engine.h"
#include <memory>

namespace CrazyDiamondMachine::EngineRegistry
{
    /**
        The list of available engines. The index of an engine in this list is what the
        per-layer "engine" choice parameter stores, so ONLY APPEND new engines at the end;
        never reorder or remove entries (it would change saved projects).
    */
    juce::StringArray getEngineNames();

    int getNumEngines();

    /** Creates the engine at the given index. Not real-time safe (allocates). */
    std::unique_ptr<Engine> createEngine (int index);
}

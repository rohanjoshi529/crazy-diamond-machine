#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace CrazyDiamondMachine::AboutBox
{
    /** Text shown in the About box: name, developer, version and build date. */
    juce::String getAboutText();

    /** Shows the About box asynchronously, centred over the given component. */
    void show (juce::Component* associatedComponent);
}

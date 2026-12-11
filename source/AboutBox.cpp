#include "AboutBox.h"

#ifndef CDM_VERSION_STRING
 #define CDM_VERSION_STRING "0.0.0"
#endif

#ifndef CDM_BUILD_DATE
 #define CDM_BUILD_DATE __DATE__
#endif

namespace CrazyDiamondMachine::AboutBox
{
    juce::String getAboutText()
    {
        // UTF-8 em dash written as escapes so the source stays plain ASCII on every compiler.
        const juce::String headline = juce::String::fromUTF8 ("Crazy Diamond Machine \xe2\x80\x94 developed by R.J.");

        return headline + "\n\n"
             + "Version " + juce::String (CDM_VERSION_STRING) + "\n"
             + "Built " + juce::String (CDM_BUILD_DATE);
    }

    void show (juce::Component* associatedComponent)
    {
        auto options = juce::MessageBoxOptions()
                           .withIconType (juce::MessageBoxIconType::InfoIcon)
                           .withTitle ("About Crazy Diamond Machine")
                           .withMessage (getAboutText())
                           .withButton ("OK", 1)
                           .withAssociatedComponent (associatedComponent);

        juce::AlertWindow::showAsync (options, nullptr);
    }
}

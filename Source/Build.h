#pragma once

/*
    Build-time identity for the bx_console AMEK 9099 clone.

    JUCE defines JucePlugin_Name per plugin target from the juce_add_plugin
    PRODUCT_NAME, so the plugin names itself; the headless test / measurement
    console apps (which define no plugin macros) fall back to the full name.
*/

#ifndef AMEK_PLUGIN_NAME
 #ifdef JucePlugin_Name
  #define AMEK_PLUGIN_NAME JucePlugin_Name
 #else
  #define AMEK_PLUGIN_NAME "Tekk Engineering AMEK 9099"
 #endif
#endif

// Number of physical "console channels" the Tolerance Modeling Technology can
// pick a tolerance set from -- a real AMEK 9098i strip lived in a large frame,
// so each instance can be voiced as a different slot for natural variance.
#define AMEK_TMT_CHANNELS 72

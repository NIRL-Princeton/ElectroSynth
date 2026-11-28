#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "smex_defines.h"
#include "Smexoscope.h"

class WaveDisplay : public juce::Component
{
public:
    WaveDisplay(Smexoscope& effect);

    void paint(juce::Graphics& g) override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    Smexoscope& effect;

    // Position of the crosshairs.
    juce::Point<int> where;

    // Which head image to draw (randomly chosen).
    int headIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveDisplay)
};

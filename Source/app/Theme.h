#pragma once

// Colours live here and nowhere else, so themes stay a one-file change.

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace strata
{

struct Theme
{
    juce::String name;

    juce::Colour background;
    juce::Colour panel;
    juce::Colour cellOff;
    juce::Colour cellOffBeat;   // first step of each beat, for orientation
    juce::Colour gridLine;
    juce::Colour text;
    juce::Colour textDim;
    juce::Colour accent;
    juce::Colour playhead;

    std::array<juce::Colour, 8> layerColours;

    [[nodiscard]] juce::Colour layerColour (std::size_t index) const
    {
        return layerColours[index % layerColours.size()];
    }

    /** Dark, high contrast. Layer colours are bright and far apart in hue so
        eight layers stay distinguishable at a glance. */
    static Theme night()
    {
        return {
            "Night",
            juce::Colour (0xff121417), juce::Colour (0xff1b1e23),
            juce::Colour (0xff262a31), juce::Colour (0xff323843),
            juce::Colour (0xff0b0c0e),
            juce::Colour (0xffe8eaed), juce::Colour (0xff8a9099),
            juce::Colour (0xffffb000), juce::Colour (0xccffffff),
            { juce::Colour (0xffff5c5c), juce::Colour (0xffffb000),
              juce::Colour (0xfff5e663), juce::Colour (0xff6bd968),
              juce::Colour (0xff3dd6d0), juce::Colour (0xff4da3ff),
              juce::Colour (0xffa58bff), juce::Colour (0xffff7ac6) }
        };
    }

    /** Light, paper-like. Layer colours are darker so they hold contrast on cream. */
    static Theme paper()
    {
        return {
            "Paper",
            juce::Colour (0xfff4f1ea), juce::Colour (0xffe8e3d8),
            juce::Colour (0xffd9d3c5), juce::Colour (0xffc9c1b0),
            juce::Colour (0xfff4f1ea),
            juce::Colour (0xff1a1a1a), juce::Colour (0xff6b665c),
            juce::Colour (0xffc2410c), juce::Colour (0xcc000000),
            { juce::Colour (0xffd62828), juce::Colour (0xffd97706),
              juce::Colour (0xffa16207), juce::Colour (0xff15803d),
              juce::Colour (0xff0e7490), juce::Colour (0xff1d4ed8),
              juce::Colour (0xff6d28d9), juce::Colour (0xffbe185d) }
        };
    }

    /** Push the theme into JUCE's stock widgets (buttons, combo boxes, menus). */
    void applyTo (juce::LookAndFeel_V4& lnf) const
    {
        using CS = juce::LookAndFeel_V4::ColourScheme;
        lnf.setColourScheme (CS { background, panel, cellOff, gridLine, text,
                                  cellOffBeat, background, accent, text });
    }
};

} // namespace strata

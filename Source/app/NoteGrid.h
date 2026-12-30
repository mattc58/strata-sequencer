#pragma once

#include "app/Theme.h"
#include "core/Song.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace strata
{

class NoteGrid final : public juce::Component
{
public:
    explicit NoteGrid (Song& s) : song (s) {}

    void setLayer (std::size_t index) { layerIndex = index; repaint(); }
    void setTheme (const Theme& t) { theme = t; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cellBounds (int row, int step) const;

    Song& song;
    Theme theme = Theme::night();
    std::size_t layerIndex = 0;

    static constexpr float labelWidth = 48.0f;
};

} // namespace strata

#pragma once

#include "app/Theme.h"
#include "core/Song.h"

#include <cstddef>
#include <juce_gui_basics/juce_gui_basics.h>

namespace strata
{

class NoteGrid final : public juce::Component
{
public:
    explicit NoteGrid (Song& s) : song (s) {}

    void setLayer (std::size_t index) {
        layerIndex = index;
        repaint();
    }
    void setTheme (const Theme& t) { theme = t; repaint(); }

    /** Step index to highlight as the playhead, or nullopt when stopped. */
    void setPlayheadStep (std::optional<std::size_t> step);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cellBounds (std::size_t row, std::size_t step) const;

    Song& song;
    Theme theme = Theme::night();
    std::size_t layerIndex = 0;
    std::optional<std::size_t> playheadStep;

    static constexpr float labelWidth = 48.0f;

    [[nodiscard]] Layer& currentLayer() { return song.layers[layerIndex]; }
};

} // namespace strata

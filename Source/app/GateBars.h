#pragma once

// The strip along the bottom of a note that shows how long it sounds. Shared
// by the grids, which each decide where their own cells are.

#include "core/Layer.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <functional>

namespace strata
{

/** Draws the gate bar for the note at noteStep. Draws nothing if that step is
    off or empty, or if its gate is exactly one step (a plain cell means a full
    step). Call it after painting the cells, so they don't cover the bar.

    cellAt    Where the cell for a step is, in the row this note is drawn on.
    isFilled  Whether that cell is filled with the layer's colour. The bar
              switches to a contrasting colour there, and stops if it's a note.
*/
void paintGateBar (juce::Graphics& g, const Layer& layer, std::size_t noteStep, juce::Colour colour,
                   const std::function<juce::Rectangle<float> (std::size_t step)>& cellAt,
                   const std::function<bool (std::size_t step)>& isFilled);

} // namespace strata

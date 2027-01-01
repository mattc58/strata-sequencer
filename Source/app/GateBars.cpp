#include "app/GateBars.h"

#include <algorithm>

namespace strata
{

void paintGateBar (juce::Graphics& g, const Layer& layer, std::size_t noteStep, juce::Colour colour,
                   const std::function<juce::Rectangle<float> (std::size_t step)>& cellAt,
                   const std::function<bool (std::size_t step)>& isFilled)
{
    const auto& note = layer.steps[noteStep];
    const auto gate = note.gateInSteps;
    if (! note.enabled || ! note.notes[0].has_value() || juce::exactlyEqual (gate, 1.0))
        return;

    // One piece of the bar per cell the note reaches, wrapping at the end of
    // the loop and stopping at the next note in the same row.
    for (std::size_t offset = 0; offset < layer.lengthInSteps && static_cast<double> (offset) < gate; ++offset)
    {
        const auto current = (noteStep + offset) % layer.lengthInSteps;
        if (offset > 0 && isFilled (current) && layer.steps[current].notes[0].has_value())
            break;

        const auto cell = cellAt (current);
        const auto fraction = static_cast<float> (std::min (gate - static_cast<double> (offset), 1.0));
        auto bar = cell.withTrimmedTop (cell.getHeight() - 10.0f)
                       .withHeight (5.0f)
                       .withWidth (cell.getWidth() * fraction);

        // Reach back over the gap so the bar looks continuous.
        if (offset > 0 && current > 0)
            bar.setLeft (cellAt (current - 1).getRight());

        g.setColour (isFilled (current) ? colour.contrasting() : colour);
        g.fillRect (bar);
    }
}

} // namespace strata

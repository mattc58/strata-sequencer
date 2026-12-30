#pragma once

// Placeholder grid (plumbing). Draws one row per visible layer, one cell per
// step, and lets you click/drag cells on and off. Cell state is held locally
// for now; once Matt's Layer has real step data, the grid should read and
// edit that instead (see TODO in the .cpp).

#include "app/Theme.h"
#include "core/Layer.h"
#include "core/Song.h"

#include <cstddef>
#include <iterator>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

namespace strata
{

class LayerGrid final : public juce::Component
{
public:
    explicit LayerGrid (Song& song);

    void setTheme (const Theme& newTheme);

    /** Which layers to show, in display order. Empty = show all. */
    void setVisibleLayers (std::vector<std::size_t> layerIndices);
    [[nodiscard]] const std::vector<std::size_t>& visibleLayers() const noexcept { return shownLayers; }

    void setSelectedLayer (std::optional<std::size_t> layerIndex);

    /** Step index to highlight as the playhead, or nullopt when stopped. */
    void setPlayheadStep (std::optional<int> step);

    /** Supplies the text shown under a layer's name, e.g. "Muse · ch 1". */
    std::function<juce::String (const Layer&)> describeDestination;

    std::function<void (std::size_t layerIndex)> onLayerSelected;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void (std::size_t layerIndex)> onLayerOpened;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    void clearLayer();


private:
    struct Hit
    {
        std::size_t layerIndex;
        std::optional<std::size_t> step; // nullopt = the row header
    };

    [[nodiscard]] std::optional<Hit> findHit (juce::Point<float> position) const;
    [[nodiscard]] juce::Rectangle<float> rowBounds (std::size_t row) const;
    [[nodiscard]] juce::Rectangle<float> cellBounds (std::size_t row, std::size_t step) const;
    void paintGateBars (juce::Graphics& g, std::size_t row) const;
    [[nodiscard]] std::size_t maxSteps() const;
    [[nodiscard]] bool cellIsOn (std::size_t layerIndex, std::size_t step) const;
    void setCell (std::size_t layerIndex, std::size_t step, bool on);
    void setCellNote (std::size_t layerIndex, std::size_t step, std::optional<int> note);
    void setCellGateLength (std::size_t layerIndex, std::size_t step, double gateInSteps);
    void toggleCellState(const std::optional<LayerGrid::Hit> hit);

    Song& song;
    Theme theme = Theme::night();

    std::vector<std::size_t> shownLayers;
    std::optional<std::size_t> selectedLayer;
    std::optional<std::size_t> playheadStep;

    bool dragPaintValue = true;

    static constexpr float headerWidth = 168.0f;
    static constexpr float cellGap = 4.0f;
    static constexpr float maxRowHeight = 72.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LayerGrid)
};

} // namespace strata

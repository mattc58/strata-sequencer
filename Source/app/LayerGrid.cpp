#include "app/LayerGrid.h"

#include <algorithm>
#include <juce_audio_basics/juce_audio_basics.h>

namespace strata
{

namespace
{
    juce::String modeName (LayerModeKind mode)
    {
        switch (mode)
        {
            case LayerModeKind::Standard:   return "Standard";
            case LayerModeKind::Chord:      return "Chord";
            case LayerModeKind::Arpeggio:   return "Arpeggio";
            case LayerModeKind::Generative: return "Generative";
        }
        return {};
    }
} // namespace

LayerGrid::LayerGrid (Song& s) : song (s)
{
    setOpaque (true);
}

void LayerGrid::setTheme (const Theme& newTheme)
{
    theme = newTheme;
    repaint();
}

void LayerGrid::setVisibleLayers (std::vector<std::size_t> layerIndices)
{
    shownLayers = std::move (layerIndices);
    repaint();
}

void LayerGrid::setSelectedLayer (std::optional<std::size_t> layerIndex)
{
    selectedLayer = layerIndex;
    repaint();
}

void LayerGrid::setPlayheadStep (std::optional<int> step)
{
    if (step != playheadStep)
    {
        playheadStep = step;
        repaint();
    }
}

bool LayerGrid::cellIsOn (std::size_t layerIndex, int step) const
{
    return song.layers[layerIndex].steps[step].enabled;
}

void LayerGrid::setCell (std::size_t layerIndex, int step, bool on)
{
    if (cellIsOn (layerIndex, step) != on)
    {
        song.layers[layerIndex].steps[step].enabled = on;
        repaint();
    }
}

void LayerGrid::setCellNote (std::size_t layerIndex, int step, const std::optional<int> note)
{
    song.layers[layerIndex].steps[step].note = note;
    repaint();
}

void LayerGrid::setCellGateLength (std::size_t layerIndex, int step, const double gateInSteps)
{
    song.layers[layerIndex].steps[step].gateInSteps = gateInSteps;
    repaint();
}

int LayerGrid::maxSteps() const
{
    int steps = 1;
    for (auto index : shownLayers)
        steps = std::max (steps, song.layers[index].lengthInSteps);
    return steps;
}

juce::Rectangle<float> LayerGrid::rowBounds (std::size_t row) const
{
    const auto area = getLocalBounds().toFloat().reduced (12.0f);
    const auto rows = static_cast<float> (std::max<std::size_t> (shownLayers.size(), 1));
    const auto rowHeight = std::min (maxRowHeight, area.getHeight() / rows);
    return { area.getX(), area.getY() + rowHeight * static_cast<float> (row), area.getWidth(), rowHeight };
}

juce::Rectangle<float> LayerGrid::cellBounds (std::size_t row, int step) const
{
    // All rows share the column width of the longest visible layer, so steps
    // line up vertically; shorter layers simply end early.
    auto cellsArea = rowBounds (row).withTrimmedLeft (headerWidth);
    const auto cellWidth = cellsArea.getWidth() / static_cast<float> (maxSteps());

    // A slightly larger gap before each beat (every 4 steps) helps counting.
    const auto beatGap = (step % 4 == 0 && step > 0) ? cellGap : 0.0f;

    return juce::Rectangle<float> (cellsArea.getX() + cellWidth * static_cast<float> (step), cellsArea.getY(),
                                   cellWidth, cellsArea.getHeight())
        .withTrimmedLeft (beatGap * 0.5f)
        .reduced (cellGap * 0.5f);
}

void LayerGrid::paint (juce::Graphics& g)
{
    g.fillAll (theme.background);

    for (std::size_t row = 0; row < shownLayers.size(); ++row)
    {
        const auto layerIndex = shownLayers[row];
        const auto& layer = song.layers[layerIndex];
        const auto colour = theme.layerColour (layerIndex);
        const auto bounds = rowBounds (row);
        const bool isSelected = selectedLayer == layerIndex;

        // Row header: colour bar, name, mode and destination.
        auto header = bounds.withWidth (headerWidth - cellGap).reduced (0.0f, cellGap * 0.5f);
        g.setColour (isSelected ? theme.panel.brighter (0.08f) : theme.panel);
        g.fillRoundedRectangle (header, 6.0f);
        g.setColour (colour);
        g.fillRoundedRectangle (header.removeFromLeft (6.0f), 3.0f);

        auto text = header.reduced (10.0f, 4.0f);
        const auto lineHeight = std::min (18.0f, text.getHeight() / 3.0f);
        g.setColour (theme.text);
        g.setFont (juce::FontOptions (lineHeight * 0.9f, juce::Font::bold));
        g.drawText (juce::String (layer.name), text.removeFromTop (lineHeight), juce::Justification::centredLeft);
        g.setColour (theme.textDim);
        g.setFont (juce::FontOptions (lineHeight * 0.75f));
        g.drawText (modeName (layer.mode), text.removeFromTop (lineHeight), juce::Justification::centredLeft);
        if (describeDestination)
            g.drawText (describeDestination (layer), text.removeFromTop (lineHeight), juce::Justification::centredLeft, true);

        if (isSelected)
        {
            g.setColour (colour);
            g.drawRoundedRectangle (bounds.withWidth (headerWidth - cellGap).reduced (0.5f, cellGap * 0.5f), 6.0f, 1.5f);
        }

        // Cells.
        for (int step = 0; step < layer.lengthInSteps; ++step)
        {
            const auto cell = cellBounds (row, step);
            const bool on = cellIsOn (layerIndex, step);
            const std::optional<int> note = song.layers[layerIndex].steps[step].note;
            const auto noteName = note.has_value() ? juce::MidiMessage::getMidiNoteName (*note, true,
                                                                                         true, 4)
                                                   : "";

            const auto fill = on                ? (layer.muted ? colour.withAlpha (0.35f) : colour)
                              : (step % 4 == 0) ? theme.cellOffBeat
                                                : theme.cellOff;

            g.setColour (fill);
            g.fillRoundedRectangle (cell, 4.0f);

            g.setColour (fill.contrasting());
            g.drawText (noteName, cell, juce::Justification::centred);

            if (playheadStep && *playheadStep % layer.lengthInSteps == step)
            {
                g.setColour (theme.playhead);
                g.drawRoundedRectangle (cell.reduced (1.0f), 4.0f, 2.0f);
            }
        }
    }
}

// clear the currently selected layer's notes
void LayerGrid::clearLayer()
{
    for (auto& step : song.layers[selectedLayer.value()].steps)
    {
        step.note = std::nullopt;
        step.enabled = false;
    }
    repaint();
}

std::optional<LayerGrid::Hit> LayerGrid::findHit (juce::Point<float> position) const
{
    for (std::size_t row = 0; row < shownLayers.size(); ++row)
    {
        const auto bounds = rowBounds (row);
        if (! bounds.contains (position))
            continue;

        const auto layerIndex = shownLayers[row];
        if (position.x < bounds.getX() + headerWidth)
            return Hit { layerIndex, std::nullopt };

        const auto steps = song.layers[layerIndex].lengthInSteps;
        for (int step = 0; step < steps; ++step)
            if (cellBounds (row, step).expanded (cellGap * 0.5f).contains (position))
                return Hit { layerIndex, step };

        return std::nullopt;
    }
    return std::nullopt;
}

void LayerGrid::mouseDown (const juce::MouseEvent& e)
{
    const auto hit = findHit (e.position);

    if (! hit)
        return;

    if (onLayerSelected)
        onLayerSelected (hit->layerIndex);

    if (hit->step)
    {
        // right-click toggles the cell
        if (e.mods.isPopupMenu())
        {
            toggleCellState (hit);
            // dragPaintValue = ! cellIsOn (hit->layerIndex, *hit->step);
            // setCell (hit->layerIndex, *hit->step, dragPaintValue);
        }
        else if (e.mods.isLeftButtonDown())
        {
            // show the note selector
            juce::PopupMenu noteSelector;
            noteSelector.addItem (-1, "<empty>");
            noteSelector.addSeparator();
            noteSelector.addItem (1, "C");
            noteSelector.addItem (2, "C#");
            noteSelector.addItem (3, "D");
            noteSelector.addItem (4, "D#");
            noteSelector.addItem (5, "E");
            noteSelector.addItem (6, "F");
            noteSelector.addItem (7, "F#");
            noteSelector.addItem (8, "G");
            noteSelector.addItem (9, "G#");
            noteSelector.addItem (10, "A");
            noteSelector.addItem (11, "A#");
            noteSelector.addItem (12, "B");

            juce::PopupMenu octaveSelector;
            octaveSelector.addItem (1000, "0");
            octaveSelector.addItem (1001, "1");
            octaveSelector.addItem (1002, "2");
            octaveSelector.addItem (1003, "3");
            octaveSelector.addItem (1004, "4");
            octaveSelector.addItem (1005, "5");
            octaveSelector.addItem (1006, "6");
            octaveSelector.addItem (1007, "7");
            octaveSelector.addItem (1008, "8");
            noteSelector.addSeparator();
            noteSelector.addSubMenu ("Octave", octaveSelector);

            juce::PopupMenu gateSelector;
            gateSelector.addItem (2025, "25%");
            gateSelector.addItem (2050, "50%");
            gateSelector.addItem (2075, "75%");
            gateSelector.addItem (2100, "100%");
            gateSelector.addItem (2150, "150%");
            gateSelector.addItem (2200, "200%");
            gateSelector.addItem (2300, "300%");
            gateSelector.addItem (2400, "400%");
            noteSelector.addSeparator();
            noteSelector.addSubMenu ("Gate Length (steps)", gateSelector);

            const auto layerIndex = hit->layerIndex;
            const auto step = *hit->step;
            auto currentNote = song.layers[layerIndex].steps[step].note;

            auto options = juce::PopupMenu::Options();
            if (song.layers[layerIndex].steps[step].note.has_value())
            {
                auto selectedNoteIndex = (song.layers[layerIndex].steps[step].note.value() % 12) + 1;
                options = options.withInitiallySelectedItem (selectedNoteIndex);
            }

            noteSelector.showMenuAsync (options, [this, layerIndex, step, currentNote] (int result) {
                if (result == 0)
                    return;
                if (result == -1)
                    setCellNote (layerIndex, step, std::nullopt);
                else
                {
                    std::optional<int> newNote;
                    auto pitchClass = currentNote.has_value() ? currentNote.value() % 12 : 0;

                    bool turnOnCell = false; // auto enable the cell if brand new note

                    // handle a gate change
                    if (result >= 2025)
                    {
                        auto gateInSteps = (result - 2000) / 100.0;
                        setCellGateLength (layerIndex, step, gateInSteps);
                        return;
                    }
                    // octave change
                    else if (result >= 1000 && result < 2000)
                    {
                        if (! currentNote.has_value())
                        {
                            pitchClass = 0;
                            turnOnCell = true;
                        }
                        newNote = 12 * (result - 1000 + 1) + pitchClass;
                    }
                    else
                    {
                        if (currentNote.has_value())
                            newNote = 12 * (currentNote.value() / 12) + (result - 1);
                        else
                        {
                            newNote = 60 + (result - 1);
                            turnOnCell = true;
                        }
                    }

                    setCellNote (layerIndex, step, newNote);
                    if (turnOnCell)
                        setCell (layerIndex, step, true);
                }
            });
        }
    }
}

void LayerGrid::toggleCellState (const std::optional<LayerGrid::Hit> hit)
{
    dragPaintValue = ! cellIsOn (hit->layerIndex, *hit->step);
    setCell (hit->layerIndex, *hit->step, dragPaintValue);
}

void LayerGrid::mouseDrag (const juce::MouseEvent& e)
{
    // Dragging "paints" the value chosen on mouse-down, like most step sequencers.
    if (e.mods.isPopupMenu())
    {
        if (const auto hit = findHit (e.position); hit && hit->step)
            setCell (hit->layerIndex, *hit->step, dragPaintValue);
    }
}

} // namespace strata

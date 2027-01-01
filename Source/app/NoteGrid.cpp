#include "app/NoteGrid.h"
#include "app/NoteMenu.h"
#include "app/GateBars.h"

#include <cstddef>
#include <juce_audio_basics/juce_audio_basics.h>

namespace strata
{

juce::Rectangle<float> NoteGrid::cellBounds (std::size_t row, std::size_t step) const
{
    const auto area = getLocalBounds().toFloat().reduced (12.0f).withTrimmedLeft (labelWidth);
    const auto w = area.getWidth() / static_cast<float> (song.layers[layerIndex].lengthInSteps);
    const auto h = area.getHeight() / 12.0f;
    return { area.getX() + w * static_cast<float> (step), area.getY() + h * static_cast<float> (row), w, h };
}

void NoteGrid::paint (juce::Graphics& g)
{
    g.fillAll (theme.background);
    const auto& layer = currentLayer();
    const auto colour = theme.layerColour (layerIndex);

    for (std::size_t row = 0; row < 12; ++row)
    {
        const int pitchClass = 11 - static_cast<int> (row);
        g.setColour (theme.text);
        g.drawText (juce::MidiMessage::getMidiNoteName (pitchClass, true, false, 4),
                    cellBounds (row, 0).withX (12.0f).withWidth (labelWidth), juce::Justification::centred);

        for (std::size_t step = 0; step < layer.lengthInSteps; ++step)
        {
            const auto& s = layer.steps[static_cast<std::size_t> (step)];
            const bool hasNote = s.notes[0].has_value() && *s.notes[0] % 12 == pitchClass;
            const auto cell = cellBounds (row, step).reduced (2.0f);

            const auto fill = hasNote ? colour.withAlpha (s.enabled ? 1.0f : 0.35f)
                                      : (step % 4 == 0 ? theme.cellOffBeat : theme.cellOff);
            g.setColour (fill);
            g.fillRoundedRectangle (cell, 4.0f);

            if (hasNote)
            {
                g.setColour (fill.contrasting());
                g.drawText (juce::MidiMessage::getMidiNoteName (*s.notes[0], true, true, 4), cell, juce::Justification::centred);
            }

            if (playheadStep && *playheadStep % layer.lengthInSteps == step)
            {
                g.setColour (theme.playhead);
                g.drawRoundedRectangle (cell.reduced (1.0f), 4.0f, 2.0f);
            }
        }
    }

    for (std::size_t noteStep = 0; noteStep < layer.lengthInSteps; ++noteStep)
    {
        const auto& s = layer.steps[static_cast<std::size_t> (noteStep)];

        if (! s.notes[0].has_value())
            continue;

        const auto row = 11 - (static_cast<std::size_t> (s.notes[0].value()) % 12);

        const auto cellAt = [this, row] (std::size_t rowStep) { return cellBounds (row, rowStep).reduced (2.0f); };
        const auto isFilled = [this, row] (std::size_t rowStep) {
            const auto& other = song.layers[layerIndex].steps[rowStep];
            return other.enabled && other.notes[0].has_value() && 11 - *other.notes[0] % 12 == static_cast<int> (row);
        };

        paintGateBar (g, layer, noteStep, colour, cellAt, isFilled);
    }
}

void NoteGrid::mouseDown (const juce::MouseEvent& e)
{
    auto& layer = currentLayer();

    for (std::size_t row = 0; row < 12; ++row)
        for (std::size_t step = 0; step < layer.lengthInSteps; ++step)
            if (cellBounds (row, step).contains (e.position))
            {
                auto& s = layer.steps[step];
                const bool isLit = s.notes[0].has_value() && *s.notes[0] % 12 == 11 - static_cast<int> (row);

                if (e.mods.isPopupMenu())
                {
                    if (isLit)
                        s.enabled = ! s.enabled;
                }
                else if (isLit)
                {
                    showNoteMenu (song, layerIndex, step, [this] { repaint(); });
                }
                else
                {
                    const int octave = s.notes[0].value_or (60) / 12;
                    s.notes[0] = octave * 12 + (11 - static_cast<int> (row));
                    s.enabled = true;
                }
                repaint();
                return;
            }
}

void NoteGrid::setPlayheadStep (std::optional<std::size_t> step)
{
    if (step != playheadStep)
    {
        playheadStep = step;
        repaint();
    }
}

} // namespace strata

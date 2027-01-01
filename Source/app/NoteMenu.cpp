#include "NoteMenu.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace strata
{

void showNoteMenu (Song& song, std::size_t layerIndex, std::size_t step, std::function<void()> onChange)
{
    const auto currentNote = song.layers[layerIndex].steps[step].notes[0];
    const auto currentGate = song.layers[layerIndex].steps[step].gateInSteps;

    // show the note selector, item IDs are 1 + the pitch class (C = 0)
    juce::PopupMenu noteSelector;
    noteSelector.addItem (-1, "<empty>");
    noteSelector.addSeparator();
    for (int pitchClass = 0; pitchClass < 12; ++pitchClass)
        noteSelector.addItem (1 + pitchClass, juce::MidiMessage::getMidiNoteName (pitchClass, true, false, 4), true,
                              currentNote.has_value() && *currentNote % 12 == pitchClass);

    // item IDs are 1000 + the octave (middle C = C4)
    juce::PopupMenu octaveSelector;
    for (int octave = 0; octave <= 8; ++octave)
        octaveSelector.addItem (1000 + octave, juce::String (octave), true,
                                currentNote.has_value() && *currentNote / 12 - 1 == octave);
    noteSelector.addSeparator();
    noteSelector.addSubMenu ("Octave", octaveSelector);

    // item IDs are 2000 + the gate as a percentage of a step
    juce::PopupMenu gateSelector;
    for (const int percent : { 25, 50, 75, 100, 150, 200, 300, 400 })
        gateSelector.addItem (2000 + percent, juce::String (percent) + "%", true,
                              juce::exactlyEqual (currentGate, percent / 100.0));
    noteSelector.addSeparator();
    noteSelector.addSubMenu ("Gate length", gateSelector, currentNote.has_value());

    auto options = juce::PopupMenu::Options();
    if (song.layers[layerIndex].steps[step].notes[0].has_value())
    {
        auto selectedNoteIndex = (song.layers[layerIndex].steps[step].notes[0].value() % 12) + 1;
        options = options.withInitiallySelectedItem (selectedNoteIndex);
    }

    noteSelector.showMenuAsync (options, [&song, layerIndex, step, currentNote, onChange] (int result) {
        if (result == 0)
            return;

        auto& s = song.layers[layerIndex].steps[step];
        if (result == -1)
            s.notes[0] = std::nullopt;
        else
        {
            std::optional<int> newNote;
            auto pitchClass = currentNote.has_value() ? currentNote.value() % 12 : 0;

            bool turnOnCell = false; // auto enable the cell if brand new note

            // handle a gate change
            if (result >= 2025)
            {
                auto gateInSteps = (result - 2000) / 100.0;
                s.gateInSteps = gateInSteps;
                onChange();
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

            s.notes[0] = newNote;
            if (turnOnCell)
                s.enabled = true;
        }

        onChange();
    });
}

} // namespace strata

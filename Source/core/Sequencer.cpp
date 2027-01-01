#include "core/Sequencer.h"
#include "core/Types.h"
#include <algorithm>
#include <cmath>

namespace strata
{

void Sequencer::render (const Song& song, TickRange tickRange, std::vector<ScheduledEvent>& events)
{
    for (Tick tick = tickRange.begin; tick < tickRange.end; tick++)
    {
        // check for pending off-notes
        for (const auto& off : pendingOffNotes)
        {
            if (off.event.tick == tick)
                events.push_back (off);
        }
        // clean the pending off notes of any we processed
        std::erase_if (pendingOffNotes, [tick] (const ScheduledEvent& e) {
            return e.event.tick == tick;
        });
        for (size_t layerIndex = 0; layerIndex < song.layers.size(); layerIndex++)
        {
            const auto& layer = song.layers[layerIndex];

            if (layer.muted)
                continue;

            if (tick % layer.ticksPerStep == 0)
            {
                int step = (tick / layer.ticksPerStep) % layer.lengthInSteps;

                if (! layer.steps[step].enabled)
                    continue;

                for (const auto& slot : layer.steps[step].notes)
                {
                    if (! slot.has_value())
                        continue;

                    auto note = *slot;

                    auto event = MidiEvent::noteOn (tick, layer.destination.channel, note, 100);
                    ScheduledEvent scheduledEvent = { layerIndex, event };

                    // first look for a pending off note for this note
                    for (auto pon : pendingOffNotes)
                        if (pon.layerIndex == layerIndex && pon.event.data1 == note)
                        {
                            pon.event.tick = tick;
                            events.push_back (pon);
                        }
                    std::erase_if (pendingOffNotes, [layerIndex, note] (const ScheduledEvent& e) {
                        return e.layerIndex == layerIndex && e.event.data1 == note;
                    });

                    // now store the new note
                    events.push_back (scheduledEvent);

                    // keep the note for the eventual off note
                    auto stepOff = std::max<Tick> (1, std::llround (layer.steps[step].gateInSteps * layer.ticksPerStep));
                    auto noteOff = MidiEvent::noteOff (tick + stepOff,
                                                       layer.destination.channel, layer.steps[step].notes[0].value());
                    ScheduledEvent scheduledNoteOff = { layerIndex, noteOff };
                    pendingOffNotes.push_back (scheduledNoteOff);
                }
            }
        }
    }
}

void Sequencer::allNotesOff (const Song&, Tick tick, std::vector<ScheduledEvent>& events)
{
    for (auto noteOffEvent : pendingOffNotes)
    {
        // change the tick to that passed in so that it stops immediately
        noteOffEvent.event.tick = tick;
        events.push_back (noteOffEvent);
    }

    pendingOffNotes.clear();
}

} // namespace strata

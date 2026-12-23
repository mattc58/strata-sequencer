#include "core/Sequencer.h"
#include "core/Types.h"

namespace strata
{

void Sequencer::render (const Song& song, TickRange tickRange, std::vector<ScheduledEvent>& events)
{
    for (int tick = tickRange.begin; tick < tickRange.end; tick++)
    {
        for (int layerIndex = 0; layerIndex < song.layers.size(); layerIndex++)
        {
            if (song.layers[layerIndex].muted)
                continue;

            auto layer = song.layers[layerIndex];
            if (tick % layer.ticksPerStep == 0)
            {
                int step = (tick / layer.ticksPerStep) % layer.lengthInSteps;
                if ((! layer.steps[step].note.has_value()) || (! layer.steps[step].enabled))
                    continue;
                auto event = MidiEvent::noteOn (tick, layer.destination.channel, layer.steps[step].note.value(), 100);
                ScheduledEvent scheduledEvent = { static_cast<size_t>(layerIndex), event };
                events.push_back(scheduledEvent);
            }
        }
    }
}

void Sequencer::allNotesOff (const Song&, Tick, std::vector<ScheduledEvent>&) {}

} // namespace strata

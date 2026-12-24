#include "app/PlaybackEngine.h"
#include "app/MidiOutputManager.h"
#include "juce_audio_basics/juce_audio_basics.h"

namespace strata
{

PlaybackEngine::~PlaybackEngine()
{
    stopTimer();
}

void PlaybackEngine::start (double bpm)
{
    clock.setTempo (bpm);
    clock.start (juce::Time::getMillisecondCounterHiRes() / 1000.0);
    lastSliceEnded = 0;
    startTimer (1);
}

void PlaybackEngine::stop()
{
    stopTimer();
    events.clear();
    sequencer.allNotesOff(song, lastSliceEnded, events);
    sendEvents();
    clock.stop();
}

Tick PlaybackEngine::position() const { return lastSliceEnded; }

void PlaybackEngine::hiResTimerCallback()
{
    auto currentTick = clock.ticksAt (juce::Time::getMillisecondCounterHiRes() / 1000.0);
    events.clear();
    sequencer.render (song, { lastSliceEnded, currentTick }, events);
    sendEvents();
    lastSliceEnded = currentTick;
}

void PlaybackEngine::sendEvents()
{
    for (const auto& event : events)
    {
        const auto& layer = song.layers[event.layerIndex];
        juce::MidiMessage message = { event.event.status, event.event.data1, event.event.data2 };
        midiOutputs.sendNow(layer.destination, message);
    }
}

} // namespace strata

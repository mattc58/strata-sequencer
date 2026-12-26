#include "app/PlaybackEngine.h"
#include "app/MidiOutputManager.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_core/juce_core.h"

namespace strata
{

PlaybackEngine::~PlaybackEngine()
{
    stopTimer();
}

void PlaybackEngine::setTempo (double bpm)
{
    requestedBpm = bpm;
}

void PlaybackEngine::start (double bpm)
{
    requestedBpm = bpm;
    clock.setTempo (bpm);
    clock.start (juce::Time::getMillisecondCounterHiRes() / 1000.0);
    lastSliceEnded = 0;
    startTimer (1);
}

void PlaybackEngine::stop()
{
    stopTimer();
    events.clear();
    sequencer.allNotesOff (song, lastSliceEnded, events);
    sendEvents();
    clock.stop();
}

Tick PlaybackEngine::position() const { return lastSliceEnded; }

void PlaybackEngine::hiResTimerCallback()
{
    auto now = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    auto newBpm = requestedBpm.load();

    if (! juce::exactlyEqual (newBpm, clock.tempo()))
        clock.changeTempo (requestedBpm, now);

    auto currentTick = clock.ticksAt (now);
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
        midiOutputs.sendNow (layer.destination, message);
    }
}

} // namespace strata

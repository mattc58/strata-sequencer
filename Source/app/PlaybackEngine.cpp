#include "app/PlaybackEngine.h"
#include "app/MidiOutputManager.h"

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
    clock.stop();
}

void PlaybackEngine::hiResTimerCallback()
{
    auto currentTick = clock.ticksAt (juce::Time::getMillisecondCounterHiRes() / 1000.0);
    events.clear();
    sequencer.render(song, {lastSliceEnded, currentTick}, events);
    lastSliceEnded = currentTick;
    for (auto event : events)
        DBG("tick " << event.event.tick << ", status " << (int) event.event.status);
}

} // namespace strata

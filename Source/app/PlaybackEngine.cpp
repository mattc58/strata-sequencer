#include "app/PlaybackEngine.h"

namespace strata
{

PlaybackEngine::PlaybackEngine()
{
}

PlaybackEngine::~PlaybackEngine()
{
    stopTimer();
}

void PlaybackEngine::start (double bpm)
{
    clock.setTempo (bpm);
    clock.start (juce::Time::getMillisecondCounterHiRes() / 1000.0);
    numTimesCalled = 0;
    startTimer (1);
}

void PlaybackEngine::stop()
{
    stopTimer();
    clock.stop();
}

void PlaybackEngine::hiResTimerCallback()
{
    numTimesCalled++;
    if (numTimesCalled % 1000 == 0)
        DBG ("in hiResTimerCallback, ticksAt() = " << clock.ticksAt (juce::Time::getMillisecondCounterHiRes() / 1000.0));
}

} // namespace strata

#include "app/PlaybackEngine.h"

namespace strata
{

PlaybackEngine::PlaybackEngine()
{
    DBG ("in PlaybackEngine()");
}

PlaybackEngine::~PlaybackEngine()
{
    DBG ("in ~PlaybackEngine()");
    stopTimer();
}

void PlaybackEngine::hiResTimerCallback()
{
    numTimesCalled++;
    if (numTimesCalled % 1000 == 0)
        DBG ("in hiResTimerCallback");
}

} // namespace strata

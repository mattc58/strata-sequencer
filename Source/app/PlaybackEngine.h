#pragma once

#include "core/Clock.h"
#include "juce_core/juce_core.h"

namespace strata
{

class PlaybackEngine final : private juce::HighResolutionTimer
{
public:
    PlaybackEngine();
    ~PlaybackEngine() override;

    void start (double bpm);
    void stop();

private:
    int numTimesCalled = 0;
    Clock clock;

    void hiResTimerCallback() override;
};

} // namespace strata

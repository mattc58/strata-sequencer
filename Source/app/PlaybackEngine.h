#pragma once

#include "juce_core/juce_core.h"

namespace strata
{

class PlaybackEngine final : public juce::HighResolutionTimer
{
public:
    PlaybackEngine();
    ~PlaybackEngine() override;

    void hiResTimerCallback() override;

private:
    int numTimesCalled = 0;
};

} // namespace strata

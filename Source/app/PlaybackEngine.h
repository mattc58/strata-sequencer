#pragma once

#include "app/MidiOutputManager.h"
#include "core/Clock.h"
#include "core/Layer.h"
#include "core/Sequencer.h"
#include "juce_core/juce_core.h"
#include <vector>

namespace strata
{

class PlaybackEngine final : private juce::HighResolutionTimer
{
public:
    PlaybackEngine (const Song& s, MidiOutputManager& m) : song(s), midiOutputs(m) {}
    ~PlaybackEngine() override;

    void start (double bpm);
    void stop();

private:
    Clock clock;
    const Song& song;
    MidiOutputManager& midiOutputs;
    Sequencer sequencer;
    Tick lastSliceEnded = 0;
    std::vector<ScheduledEvent> events;

    void hiResTimerCallback() override;
    void sendEvents();
};

} // namespace strata

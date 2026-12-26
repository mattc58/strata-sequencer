#pragma once

#include "app/MidiOutputManager.h"
#include "core/Clock.h"
#include "core/Layer.h"
#include "core/Sequencer.h"
#include "juce_core/juce_core.h"
#include <atomic>
#include <vector>

namespace strata
{

class PlaybackEngine final : private juce::HighResolutionTimer
{
public:
    PlaybackEngine (const Song& s, MidiOutputManager& m) : song (s), midiOutputs (m) {}
    ~PlaybackEngine() override;

    void setTempo (double bpm);
    void start (double bpm);
    void stop();

    Tick position() const;

private:
    std::atomic<double> requestedBpm = 0;
    Clock clock;
    const Song& song;
    MidiOutputManager& midiOutputs;
    Sequencer sequencer;
    std::atomic<Tick> lastSliceEnded = 0;
    std::vector<ScheduledEvent> events;

    void hiResTimerCallback() override;
    void sendEvents();
};

} // namespace strata

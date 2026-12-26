#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only. Interface is a suggestion, change anything.
// ============================================================================
//
// The Clock owns the one mapping between musical time (ticks) and wall-clock
// time (seconds). Nothing else in the core should know what a second is.
//
// Suggested approach:
//  - Internal mode: anchor = (wallTime0, tick0) captured at start or at every
//    tempo change. tick(t) = tick0 + (t - wallTime0) * bpm/60 * kTicksPerQuarter.
//    Re-anchoring on tempo change keeps the position continuous.
//  - External mode (follow REAPER etc.): each incoming 0xF8 clock pulse is
//    kTicksPerMidiClock ticks. Smooth the measured pulse interval (a simple
//    one-pole filter or a DLL) to estimate tempo, because USB MIDI jitter
//    is a few ms. 0xFA Start, 0xFB Continue, 0xFC Stop and 0xF2 Song Position
//    Pointer (in 16ths = 240 ticks) set the transport.
//  - Sending clock is just another event stream: emit 0xF8 every
//    kTicksPerMidiClock ticks through the same scheduler as notes.
//
// Threading: the scheduler thread reads the clock, the UI sets tempo. A
// std::atomic<double> for bpm plus re-anchoring on the scheduler thread is
// usually enough.

#include "core/Types.h"

namespace strata
{

class Clock
{
public:
    enum class Source
    {
        Internal,
        ExternalMidi
    };

    void changeTempo (double bpm, double now); // change while playing
    void setTempo (double bpm);
    [[nodiscard]] double tempo() const noexcept;

    void setSource (Source source);
    [[nodiscard]] Source source() const noexcept;

    /** Transport. wallTimeSeconds is a monotonic time, e.g. from
        juce::Time::getMillisecondCounterHiRes() / 1000. */
    void start (double wallTimeSeconds);
    void stop();
    [[nodiscard]] bool isRunning() const noexcept;

    [[nodiscard]] Tick ticksAt (double wallTimeSeconds) const;
    [[nodiscard]] double secondsAt (Tick tick) const;

    // TODO(Matt): external sync entry points, e.g.
    // void midiClockPulse (double wallTimeSeconds);
    // void midiSongPosition (int sixteenths);

private:
    double bpm = 120.0;
    Source clockSource = Source::Internal;
    bool running = false;
    double startTime = 0.0;
    Tick startTick = 0;
};

} // namespace strata

#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only. Interface is a suggestion, change anything.
// ============================================================================
//
// The Sequencer turns a Song into MIDI events for a window of musical time.
// It never sleeps, never touches a MIDI port and never looks at a clock.
// That makes it a pure function of (song, tick range) and easy to test.
//
// The playback loop (plumbing, will live in the app) is the classic
// "lookahead scheduler":
//
//   every ~2-5 ms on a dedicated high-priority thread:
//       now        = clock.ticksAt (wallNow)
//       horizon    = clock.ticksAt (wallNow + lookahead)   // lookahead ~20-50 ms
//       sequencer.render ({ lastHorizon, horizon }, events)
//       for each event: send at wall time clock.secondsAt (event.tick)
//       lastHorizon = horizon
//
// Because each window starts exactly where the previous one ended, no step is
// ever skipped or doubled, even if the thread wakes late. Lookahead trades
// latency on edits for robustness against jitter.
//
// Things to decide:
//  - Note-offs that fall in a later window: track "pending offs" per layer.
//  - Stopping: flush pending note-offs so nothing hangs.
//  - UI edits while playing: the UI thread mutates the Song while this thread
//    reads it. Simplest safe option: the UI publishes an immutable snapshot
//    (std::shared_ptr<const Song>, swapped atomically) and render() reads the
//    latest snapshot at the top of each call.

#include "core/Layer.h"
#include "core/Types.h"

#include <cstddef>
#include <vector>

namespace strata
{

/** An event plus which layer produced it; the app maps layer -> MidiDestination. */
struct ScheduledEvent
{
    std::size_t layerIndex = 0;
    MidiEvent event;
};

class Sequencer
{
public:
    /** Append every event that falls inside range to out, in tick order. */
    void render (const Song& song, TickRange range, std::vector<ScheduledEvent>& out);

    /** Called on stop/jump: emit note-offs for anything still sounding. */
    void allNotesOff (const Song& song, Tick at, std::vector<ScheduledEvent>& out);

private:
    /** Keep a list of on notes that will need to be off at some point */
    std::vector<ScheduledEvent> pendingOffNotes;

};

} // namespace strata

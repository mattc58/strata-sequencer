#include "core/Clock.h"

// TODO(Matt): stub bodies so the app links. Replace with the real thing.

namespace strata
{

void Clock::setTempo (double newBpm)               { bpm = newBpm; }
double Clock::tempo() const noexcept               { return bpm; }
void Clock::setSource (Source s)                   { clockSource = s; }
Clock::Source Clock::source() const noexcept       { return clockSource; }
void Clock::start (double /*wallTimeSeconds*/)     { running = true; }
void Clock::stop()                                 { running = false; }
bool Clock::isRunning() const noexcept             { return running; }
Tick Clock::ticksAt (double /*wallTimeSeconds*/) const { return 0; }
double Clock::secondsAt (Tick /*tick*/) const      { return 0.0; }

} // namespace strata

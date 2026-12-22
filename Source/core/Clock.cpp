#include "core/Clock.h"
#include <cmath>

// TODO(Matt): stub bodies so the app links. Replace with the real thing.

namespace strata
{

void Clock::setTempo (double newBpm)               { bpm = newBpm; }
double Clock::tempo() const noexcept               { return bpm; }
void Clock::setSource (Source s)                   { clockSource = s; }
Clock::Source Clock::source() const noexcept       { return clockSource; }

void Clock::start (double wallTimeSeconds) {
    startTime = wallTimeSeconds;
    running = true;
}

void Clock::stop()                                 { running = false; }
bool Clock::isRunning() const noexcept             { return running; }

Tick Clock::ticksAt (double wallTimeSeconds) const {
    double secondsElapsed = wallTimeSeconds - startTime;
    double beatsElapsed = (bpm / 60) * secondsElapsed;
    double ticksElapsed = beatsElapsed * 960;
    return static_cast<Tick> (std::llround(ticksElapsed));
}

double Clock::secondsAt (Tick tick) const {
    double beatsElapsed = tick / 960;
    double secondsElapsed = beatsElapsed / (bpm / 60);
    return startTime + secondsElapsed;
}

} // namespace strata

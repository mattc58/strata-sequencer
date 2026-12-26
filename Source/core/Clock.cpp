#include "core/Clock.h"
#include "core/Types.h"
#include <cmath>

namespace strata
{

void Clock::setTempo (double newBpm) { bpm = newBpm; }
double Clock::tempo() const noexcept { return bpm; }
void Clock::setSource (Source s) { clockSource = s; }
Clock::Source Clock::source() const noexcept { return clockSource; }

void Clock::changeTempo (double bpm, double now)
{
    auto ticks = ticksAt (now);
    startTick = ticks;
    startTime = now;
    setTempo (bpm);
}

void Clock::start (double wallTimeSeconds)
{
    startTime = wallTimeSeconds;
    startTick = 0;
    running = true;
}

void Clock::stop() { running = false; }
bool Clock::isRunning() const noexcept { return running; }

Tick Clock::ticksAt (double wallTimeSeconds) const
{
    double secondsElapsed = wallTimeSeconds - startTime;
    double beatsElapsed = (bpm / 60) * secondsElapsed;
    double ticksElapsed = startTick + (beatsElapsed * kTicksPerQuarter);
    return static_cast<Tick> (std::llround (ticksElapsed));
}

double Clock::secondsAt (Tick tick) const
{
    double beatsElapsed = (static_cast<double> (tick) - startTick) / kTicksPerQuarter;
    double secondsElapsed = beatsElapsed / (bpm / 60);
    return startTime + secondsElapsed;
}

} // namespace strata

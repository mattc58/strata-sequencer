#include "core/Clock.h"
#include "core/Types.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

// --- Plumbing types: these run in CI today ---------------------------------

TEST_CASE ("TickRange is half-open", "[types]")
{
    constexpr strata::TickRange r { 0, 960 };
    STATIC_REQUIRE (r.contains (0));
    STATIC_REQUIRE (r.contains (959));
    STATIC_REQUIRE_FALSE (r.contains (960));
    STATIC_REQUIRE (r.length() == 960);
}

TEST_CASE ("MIDI clock divides the tick grid evenly", "[types]")
{
    STATIC_REQUIRE (strata::kTicksPerQuarter % 24 == 0);
    STATIC_REQUIRE (strata::kTicksPerMidiClock == 40);
}

TEST_CASE ("MidiEvent note helpers encode channel and clamp to 7 bits", "[types]")
{
    constexpr auto on = strata::MidiEvent::noteOn (10, 16, 60, 100);
    STATIC_REQUIRE (on.status == 0x9f);
    STATIC_REQUIRE (on.data1 == 60);
    STATIC_REQUIRE (on.data2 == 100);

    constexpr auto off = strata::MidiEvent::noteOff (20, 1, 60);
    STATIC_REQUIRE (off.status == 0x80);
}

// --- Matt's Clock: hidden until implemented. Run with ./strata_tests "[clock]"

TEST_CASE ("Internal clock maps seconds to ticks at the set tempo", "[.][matt][clock]")
{
    strata::Clock clock;
    clock.setTempo (120.0);
    clock.start (100.0);

    CHECK (clock.ticksAt (100.0) == 0);
    CHECK (clock.ticksAt (100.5) == strata::kTicksPerQuarter); // one beat at 120 bpm
    CHECK (clock.secondsAt (240) == Catch::Approx (100.125).epsilon (1e-6));
    CHECK (clock.secondsAt (strata::kTicksPerQuarter * 4) == Catch::Approx (102.0));
}

#include "core/Sequencer.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("render starts a note on its step", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, 60 }; // second step, tick 240

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 236, 238 }, out);
    CHECK (out.empty());

    sequencer.render (song, { 238, 242 }, out);
    REQUIRE (out.size() == 1);
    CHECK (out[0].event == strata::MidiEvent::noteOn (240, 1, 60, 100));

    out.clear();
    sequencer.render (song, { 4078, 4082 }, out); // second time around the loop
    REQUIRE (out.size() == 1);
    CHECK (out[0].event.tick == 4080);
}

TEST_CASE ("a step on the boundary of two ranges plays once", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, 60 };

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 238, 240 }, out);
    sequencer.render (song, { 240, 242 }, out);
    CHECK (out.size() == 1);
}

TEST_CASE ("a disabled step stays silent even if it has a note", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { false, 60 };

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 238, 242 }, out);
    CHECK (out.empty());
}

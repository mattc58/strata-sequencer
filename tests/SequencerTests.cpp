#include "core/Sequencer.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("render starts a note on its step", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, { 60 } }; // second step, tick 240

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 236, 238 }, out);
    CHECK (out.empty());

    sequencer.render (song, { 238, 242 }, out);
    REQUIRE (out.size() == 1);
    CHECK (out[0].event == strata::MidiEvent::noteOn (240, 1, 60, 100));

    sequencer.allNotesOff (song, 242, out);
    out.clear();
    sequencer.render (song, { 4078, 4082 }, out); // second time around the loop
    REQUIRE (out.size() == 1);
    CHECK (out[0].event.tick == 4080);
}

TEST_CASE ("a step on the boundary of two ranges plays once", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, { 60 } };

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

TEST_CASE ("a note stops half a step after it starts", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, 60 };

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 238, 242 }, out); // note starts at 240
    out.clear();

    sequencer.render (song, { 242, 360 }, out); // still sounding
    CHECK (out.empty());

    song.layers[0].muted = true; // muting mustn't leave it hanging
    sequencer.render (song, { 360, 362 }, out);
    REQUIRE (out.size() == 1);
    CHECK (out[0].event == strata::MidiEvent::noteOff (360, 1, 60));

    out.clear();
    sequencer.render (song, { 362, 480 }, out); // and it only stops once
    CHECK (out.empty());
}

TEST_CASE ("allNotesOff stops whatever is still sounding", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, { 60 } };

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 238, 242 }, out); // note starts at 240
    out.clear();

    sequencer.allNotesOff (song, 300, out); // Stop pressed mid-note
    REQUIRE (out.size() == 1);
    CHECK (out[0].event == strata::MidiEvent::noteOff (300, 1, 60));

    out.clear();
    sequencer.render (song, { 300, 480 }, out); // nothing left to stop
    CHECK (out.empty());
}

TEST_CASE ("repeating a held note stops it first", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, { 60 }, 2.5 };
    song.layers[0].steps[2] = { true, { 60 }, 1.0 };

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;
    sequencer.render (song, { 0, 1500 }, out);

    REQUIRE (out.size() == 4);
    CHECK (out[0].event == strata::MidiEvent::noteOn (240, 1, 60, 100));
    CHECK (out[1].event == strata::MidiEvent::noteOff (480, 1, 60));
    CHECK (out[2].event == strata::MidiEvent::noteOn (480, 1, 60, 100));
    CHECK (out[3].event == strata::MidiEvent::noteOff (720, 1, 60));
}


TEST_CASE ("a chord starts and stops every note", "[render]")
{
    strata::Song song;
    song.layers.emplace_back();
    song.layers[0].steps[1] = { true, { 48, 52, 55, 60 } }; // C3-E3-G3-C4

    strata::Sequencer sequencer;
    std::vector<strata::ScheduledEvent> out;

    sequencer.render (song, { 238, 242 }, out); // chord starts at 240
    REQUIRE (out.size() == 4);
    CHECK (out[0].event == strata::MidiEvent::noteOn (240, 1, 48, 100));
    CHECK (out[1].event == strata::MidiEvent::noteOn (240, 1, 52, 100));
    CHECK (out[2].event == strata::MidiEvent::noteOn (240, 1, 55, 100));
    CHECK (out[3].event == strata::MidiEvent::noteOn (240, 1, 60, 100));

    out.clear();
    sequencer.render (song, { 242, 480 }, out); // and stops at 360
    REQUIRE (out.size() == 4);
    CHECK (out[0].event == strata::MidiEvent::noteOff (360, 1, 48));
    CHECK (out[1].event == strata::MidiEvent::noteOff (360, 1, 52));
    CHECK (out[2].event == strata::MidiEvent::noteOff (360, 1, 55));
    CHECK (out[3].event == strata::MidiEvent::noteOff (360, 1, 60));
}

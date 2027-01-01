#include "core/Song.h"

#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include <cstddef>
#include <optional>
#include <string>

TEST_CASE ("a song survives save and load", "[serialization]")
{
    // Every value here differs from its default, so a field that is
    // forgotten in to_json or from_json shows up as a failure.
    strata::Layer bass;
    bass.name = "Bass";
    bass.destination = { "strata:virtual", 3 };
    bass.mode = strata::LayerModeKind::Arpeggio;
    bass.lengthInSteps = 8;
    bass.ticksPerStep = 480;
    bass.muted = true;
    bass.steps.resize (8);
    bass.steps[0] = { true, 60 };
    bass.steps[1] = { true, {} }; // enabled, but no note picked
    bass.steps[2] = { false, 0 };           // MIDI note 0 is a real note, not "empty"
    bass.steps[3] = { true, { 60 }, 3 }; // 3-step gate length
    bass.steps[4] = { true, { 48, 52, 55, 60 } }; // chord

    strata::Song song;
    song.bpm = 97.5;
    song.layers = { bass, strata::Layer {} };

    // Go through text, the same way the app writes and reads its file.
    const std::string text = nlohmann::json (song).dump();
    const auto loaded = nlohmann::json::parse (text).get<strata::Song>();

    CHECK (loaded.bpm == song.bpm);
    REQUIRE (loaded.layers.size() == song.layers.size());

    for (std::size_t i = 0; i < song.layers.size(); ++i)
    {
        CAPTURE (i);
        const auto& before = song.layers[i];
        const auto& after = loaded.layers[i];

        CHECK (after.name == before.name);
        CHECK (after.destination == before.destination);
        CHECK (after.mode == before.mode);
        CHECK (after.lengthInSteps == before.lengthInSteps);
        CHECK (after.ticksPerStep == before.ticksPerStep);
        CHECK (after.muted == before.muted);
        REQUIRE (after.steps.size() == song.layers[i].maxLengthInSteps);

        for (std::size_t s = 0; s < before.steps.size(); ++s)
        {
            CAPTURE (s);
            CHECK (after.steps[s].enabled == before.steps[s].enabled);
            CHECK (after.steps[s].gateInSteps == before.steps[s].gateInSteps);
            CHECK (after.steps[s].notes == before.steps[s].notes);
        }
    }
}

TEST_CASE ("a step saved before polyphony still loads", "[serialization]")
{
    const auto step = nlohmann::json::parse (R"({ "enabled": true, "note": 60, "gateInSteps": 2.0 })")
                          .get<strata::Step>();

    CHECK (step.enabled);
    CHECK (step.notes[0] == 60);
    CHECK (! step.notes[1].has_value());
    CHECK (step.gateInSteps == 2.0);
}

// Tests for Matt's Scale. Hidden ([.]) until the implementation lands.
// Run with:  ./strata_tests "[scale]"

#include "core/Scale.h"

#include <catch2/catch_test_macros.hpp>

using strata::Scale;
using strata::ScaleType;

TEST_CASE ("D Phrygian membership", "[.][matt][scale]")
{
    const Scale dPhrygian { 2, ScaleType::Phrygian }; // D Eb F G A Bb C

    CHECK (dPhrygian.contains (62));   // D4
    CHECK (dPhrygian.contains (63));   // Eb4
    CHECK_FALSE (dPhrygian.contains (64)); // E4
    CHECK (dPhrygian.contains (72));   // C5
    CHECK_FALSE (dPhrygian.contains (61)); // C#4
}

TEST_CASE ("Quantize to C major", "[.][matt][scale]")
{
    const Scale cMajor { 0, ScaleType::Major };

    CHECK (cMajor.quantize (60) == 60);
    CHECK (cMajor.quantize (61) == 60); // C# -> C (ties round down)
    CHECK (cMajor.quantize (66) == 65); // F# -> F
}

TEST_CASE ("Scale degrees wrap octaves", "[.][matt][scale]")
{
    const Scale cMajor { 0, ScaleType::Major };

    CHECK (cMajor.degreeToNote (0) == 60);
    CHECK (cMajor.degreeToNote (2) == 64);
    CHECK (cMajor.degreeToNote (7) == 72);
    CHECK (cMajor.degreeToNote (-1) == 59);
}

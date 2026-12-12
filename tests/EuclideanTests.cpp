// Tests for Matt's Euclidean generator. Tagged [.] (hidden) + [matt] so CI
// doesn't fail on the stub. Run them with:  ./strata_tests "[euclid]"
// When the implementation lands, drop the "[.]" so they run everywhere.

#include "core/Euclidean.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

namespace
{
    std::string asText (const std::vector<bool>& pattern)
    {
        std::string s;
        for (bool hit : pattern)
            s += hit ? 'x' : '.';
        return s;
    }
} // namespace

TEST_CASE ("Euclidean rhythms match Toussaint's canonical forms", "[.][matt][euclid]")
{
    CHECK (asText (strata::euclideanRhythm (8, 3)) == "x..x..x.");
    CHECK (asText (strata::euclideanRhythm (8, 5)) == "x.xx.xx.");
    CHECK (asText (strata::euclideanRhythm (16, 4)) == "x...x...x...x...");
    CHECK (asText (strata::euclideanRhythm (13, 5)) == "x..x.x..x.x..");
}

TEST_CASE ("Euclidean edge cases", "[.][matt][euclid]")
{
    CHECK (asText (strata::euclideanRhythm (4, 0)) == "....");
    CHECK (asText (strata::euclideanRhythm (4, 4)) == "xxxx");
    CHECK (strata::euclideanRhythm (0, 0).empty());
}

TEST_CASE ("Euclidean rotation shifts right", "[.][matt][euclid]")
{
    CHECK (asText (strata::euclideanRhythm (8, 3, 1)) == ".x..x..x");
    CHECK (asText (strata::euclideanRhythm (8, 3, 8)) == "x..x..x.");
}

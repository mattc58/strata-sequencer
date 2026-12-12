#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only.
// ============================================================================
//
// Spread `pulses` hits as evenly as possible over `steps`, then rotate.
// E(3, 8) = x . . x . . x .   (the tresillo)
// E(5, 8) = x . x x . x x .   (cinquillo)
//
// Approaches, from simplest to most "historical":
//  - Bresenham / bucket: for i in 0..steps, hit if (i * pulses) % steps < pulses
//    (or compare floor((i+1)*p/s) with floor(i*p/s)). A one-liner, easy to test.
//    Note: gives a rotation of the canonical pattern; rotate to start on a hit.
//  - Bjorklund's algorithm (Toussaint's paper, "The Euclidean Algorithm
//    Generates Traditional Musical Rhythms"): repeatedly pairs remainders,
//    like Euclid's GCD. Produces the canonical forms directly.
//
// Ready-made tests are in tests/EuclideanTests.cpp, tagged [matt] so CI skips
// them until you're ready: ./strata_tests "[euclid]"

#include <vector>

namespace strata
{

/** steps >= 0, 0 <= pulses <= steps. rotation shifts the pattern to the right. */
[[nodiscard]] std::vector<bool> euclideanRhythm (int steps, int pulses, int rotation = 0);

} // namespace strata

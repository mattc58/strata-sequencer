#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only.
// ============================================================================
//
// Harmonization help, e.g. "generate a chord layer that fits this bass line".
//
// A gentle path in:
//  1. Diatonic triads: for each bass note, build the in-scale triad on that
//     degree (stack thirds within the Scale). Already sounds reasonable.
//  2. Choose between candidates: each bass note fits several chords (as
//     root, third or fifth). Score candidates by functional movement
//     (e.g. V -> I) and pick the best path with a tiny dynamic program.
//  3. Voice leading: pick inversions that minimize total semitone movement
//     between consecutive chords.

#include "core/Scale.h"

#include <span>
#include <vector>

namespace strata
{

struct Chord
{
    std::vector<int> notes; // MIDI note numbers, low to high
};

/** One chord per bass note, each chord fitting the scale. */
[[nodiscard]] std::vector<Chord> harmonizeBassLine (std::span<const int> bassNotes, const Scale& scale);

} // namespace strata

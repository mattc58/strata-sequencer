#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only.
// ============================================================================
//
// A scale = root pitch class + a set of intervals. "D Phrygian" is
// root 2 with intervals {0, 1, 3, 5, 7, 8, 10}.
//
// Ideas:
//  - Store the scale as a 12-bit mask (std::bitset<12> or uint16_t). contains()
//    becomes one bit test, and modes are rotations of the major-scale mask.
//  - quantize(): nearest in-scale note; decide how ties break (down is the
//    usual choice; some sequencers let the user pick).
//  - degreeToNote(): lets layers store scale degrees, so changing key or mode
//    re-voices the whole song. Worth deciding early (see Layer.h).

#include <string_view>

namespace strata
{

enum class ScaleType
{
    Chromatic,
    Major, NaturalMinor, HarmonicMinor, MelodicMinor,
    Dorian, Phrygian, Lydian, Mixolydian, Locrian,
    MajorPentatonic, MinorPentatonic
};

class Scale
{
public:
    /** root: pitch class 0..11, 0 = C. */
    Scale (int root, ScaleType type);

    [[nodiscard]] int root() const noexcept { return rootPitchClass; }
    [[nodiscard]] ScaleType type() const noexcept { return scaleType; }

    [[nodiscard]] bool contains (int midiNote) const;
    [[nodiscard]] int quantize (int midiNote) const;

    /** degree 0 = root in octave `octave` (MIDI octave, C4 = 60). Degrees may
        be negative or exceed the scale size and wrap into other octaves. */
    [[nodiscard]] int degreeToNote (int degree, int octave = 4) const;

    [[nodiscard]] static std::string_view name (ScaleType type);

private:
    int rootPitchClass = 0;
    ScaleType scaleType = ScaleType::Chromatic;
};

} // namespace strata

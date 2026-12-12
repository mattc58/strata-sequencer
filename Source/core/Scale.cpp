#include "core/Scale.h"

// TODO(Matt): stub bodies so the app links. Behaves like a chromatic scale.

namespace strata
{

Scale::Scale (int r, ScaleType t) : rootPitchClass (r), scaleType (t) {}

bool Scale::contains (int) const                  { return true; }
int Scale::quantize (int midiNote) const          { return midiNote; }
int Scale::degreeToNote (int degree, int octave) const { return (octave + 1) * 12 + rootPitchClass + degree; }
std::string_view Scale::name (ScaleType)          { return "TODO"; }

} // namespace strata

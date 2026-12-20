#pragma once

// The song/layer data model.
// The outer shape (name, destination, mode, length) is plumbing so the UI and
// save/load have something to hold. What a layer *contains* is Matt's call.

#include "core/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace strata
{

    enum class LayerModeKind
    {
        Standard,   // one note (mono) or several (poly) per cell
        Chord,      // whole chords per cell, e.g. C maj
        Arpeggio,   // arpeggiates its own notes or another (chord) layer
        Generative  // algorithmic
    };

    struct Step
    {
        bool enabled = false;
        std::optional<int> note;
    };

    struct Layer
    {
        std::string name;
        MidiDestination destination;
        LayerModeKind mode = LayerModeKind::Standard;

        int lengthInSteps = 16;
        Tick ticksPerStep = kTicksPerQuarter / 4; // 16th notes

        bool muted = false;

        // TODO(Matt): the actual step content. Some questions worth deciding first:
        //  - One Step type for all modes (notes + velocity + gate + probability…),
        //    or a std::variant of per-mode step types?
        //  - Do steps hold absolute MIDI notes or scale degrees (so changing the
        //    song's scale re-voices everything)?
        //  - Where do per-mode settings live (arp rate/pattern, generator seed)?
        std::vector<Step> steps;

        Layer() : steps(static_cast<std::size_t> (lengthInSteps)) {}
    };

    struct Song
    {
        double bpm = 120.0;
        std::vector<Layer> layers;
        // TODO(Matt): song-level scale/key, swing, and how layers combine
        // into sections or a song arrangement.
    };

} // namespace strata

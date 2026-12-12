#pragma once

// ============================================================================
//  TODO(Matt): yours. Stub only. Interface is a suggestion, change anything.
// ============================================================================
//
// One LayerMode per mode kind (Standard, Chord, Arpeggio, Generative). The
// Sequencer asks the layer's mode to render the layer for a tick range.
//
// Design alternatives worth a thought before writing four subclasses:
//  - Virtual interface (below): easy to add modes, each mode keeps its own state.
//  - std::variant<StandardMode, ChordMode, ...> + std::visit: no heap, value
//    semantics, the compiler tells you when you forgot a mode.
//  - Arpeggio reading *another* layer's chords means modes may need the whole
//    Song, not just their own Layer.
//
// Generators (Euclidean, scales, harmony) are separate free functions so every
// mode can use them, and so they can be unit-tested in isolation.

#include "core/Layer.h"
#include "core/Sequencer.h"

#include <memory>
#include <vector>

namespace strata
{

class LayerMode
{
public:
    virtual ~LayerMode() = default;

    virtual void render (const Song& song, std::size_t layerIndex, TickRange range,
                         std::vector<ScheduledEvent>& out) = 0;
};

[[nodiscard]] std::unique_ptr<LayerMode> makeLayerMode (LayerModeKind kind);

} // namespace strata

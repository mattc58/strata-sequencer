#pragma once

// Small vocabulary types shared by the core and the app.
// Plumbing (Claude). Matt: reshape freely if the engine wants something different.

#include <compare>
#include <cstdint>
#include <string>

namespace strata
{

/** Musical time. Everything inside the core is measured in ticks, never seconds.
    The Clock is the only thing that knows how ticks map to wall-clock time. */
using Tick = std::int64_t;

/** 960 PPQ divides cleanly by 2, 3, 4, 5, 6, 8, 10, 12, 16, 24, 32, 64 and by 24
    (MIDI clock), so triplets, quintuplets and clock pulses all land on whole ticks. */
inline constexpr Tick kTicksPerQuarter = 960;
inline constexpr Tick kTicksPerMidiClock = kTicksPerQuarter / 24;

/** Half-open range [begin, end) of ticks. */
struct TickRange
{
    Tick begin = 0;
    Tick end = 0;

    [[nodiscard]] constexpr bool contains (Tick t) const noexcept { return t >= begin && t < end; }
    [[nodiscard]] constexpr Tick length() const noexcept          { return end - begin; }
    [[nodiscard]] constexpr bool empty() const noexcept           { return end <= begin; }

    auto operator<=> (const TickRange&) const = default;
};

/** Where a layer's notes go: a specific MIDI output port *and* a channel.
    portId is the stable device identifier the OS gives us (JUCE's
    MidiDeviceInfo::identifier), not the display name, so it survives renames
    and duplicate device names. */
struct MidiDestination
{
    std::string portId;
    int channel = 1; // 1..16, as musicians count

    auto operator<=> (const MidiDestination&) const = default;
};

/** A single short MIDI message scheduled at a tick. Deliberately tiny and
    trivially copyable so it can travel through lock-free queues later. */
struct MidiEvent
{
    Tick tick = 0;
    std::uint8_t status = 0;
    std::uint8_t data1 = 0;
    std::uint8_t data2 = 0;

    [[nodiscard]] static constexpr MidiEvent noteOn (Tick t, int channel, int note, int velocity) noexcept
    {
        return { t, static_cast<std::uint8_t> (0x90 | ((channel - 1) & 0x0f)),
                 static_cast<std::uint8_t> (note & 0x7f), static_cast<std::uint8_t> (velocity & 0x7f) };
    }

    [[nodiscard]] static constexpr MidiEvent noteOff (Tick t, int channel, int note) noexcept
    {
        return { t, static_cast<std::uint8_t> (0x80 | ((channel - 1) & 0x0f)),
                 static_cast<std::uint8_t> (note & 0x7f), 0 };
    }

    auto operator<=> (const MidiEvent&) const = default;
};

} // namespace strata

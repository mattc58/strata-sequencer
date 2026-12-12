#pragma once

// Plumbing: discovers MIDI outputs, owns the open ports, and exposes Strata's
// own virtual output on macOS/Linux so soft synths (Pigments, VCV Rack) and
// DAWs (REAPER) can simply pick "Strata" as their MIDI input.

#include "core/Types.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace strata
{

class MidiOutputManager
{
public:
    struct Port
    {
        juce::String id;    // stable identifier, goes into MidiDestination::portId
        juce::String name;  // what the user sees
        bool isVirtual = false;
    };

    /** Id used for Strata's own virtual output. It is created by us, so the OS
        identifier changes between runs; this fixed id keeps saved projects stable. */
    static inline const juce::String virtualPortId { "strata:virtual" };
    static inline const juce::String virtualPortName { "Strata" };

    MidiOutputManager();
    ~MidiOutputManager();

    /** All outputs: Strata's virtual port first (when supported), then hardware/IAC. */
    [[nodiscard]] std::vector<Port> availablePorts() const;
    [[nodiscard]] juce::String displayName (const juce::String& portId) const;
    [[nodiscard]] static bool supportsVirtualPort() noexcept;

    /** Send immediately. Opens the port on first use. Returns false if the port
        is gone. Call from the message thread for now; see the note in the .cpp. */
    bool sendNow (const MidiDestination& destination, const juce::MidiMessage& message);

    /** Timestamped send: JUCE delivers these from its own background thread at
        the given time. This is the hook Matt's lookahead scheduler will use. */
    bool sendAt (const MidiDestination& destination, const juce::MidiBuffer& messages,
                 double startMillisecondCounter, double ticksPerSecond);

    /** A short C4 on the destination, to check routing without the engine. */
    void sendTestNote (const MidiDestination& destination, int note = 60);

    /** CC 123 (all notes off) on every channel of every open port. */
    void panic();

    /** Called on the message thread when devices appear or disappear. */
    std::function<void()> onPortsChanged;

private:
    juce::MidiOutput* outputFor (const juce::String& portId);
    void handleDeviceListChange();

    std::unique_ptr<juce::MidiOutput> virtualOutput;
    std::map<juce::String, std::unique_ptr<juce::MidiOutput>> openOutputs;
    juce::MidiDeviceListConnection deviceListConnection;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiOutputManager)
};

} // namespace strata

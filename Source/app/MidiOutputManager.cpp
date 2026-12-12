#include "app/MidiOutputManager.h"

#include <algorithm>

// Threading note: open/close happens on the message thread (constructor, device
// list changes, first send from the UI). When the playback thread arrives, it
// should only *send* to already-open ports, e.g. by opening every port used by
// a layer when playback starts. juce::MidiOutput::sendMessageNow is safe to call
// from any thread; the map of open ports is not, so guard it (or freeze it
// during playback) at that point.

namespace strata
{

MidiOutputManager::MidiOutputManager()
{
    if (supportsVirtualPort())
        virtualOutput = juce::MidiOutput::createNewDevice (virtualPortName);

    deviceListConnection = juce::MidiDeviceListConnection::make ([this] { handleDeviceListChange(); });
}

MidiOutputManager::~MidiOutputManager()
{
    panic();
}

bool MidiOutputManager::supportsVirtualPort() noexcept
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
    return true;
   #else
    return false; // Windows needs a loopback driver (loopMIDI) or Windows MIDI Services
   #endif
}

std::vector<MidiOutputManager::Port> MidiOutputManager::availablePorts() const
{
    std::vector<Port> ports;

    if (virtualOutput != nullptr)
        ports.push_back ({ virtualPortId, virtualPortName + " (virtual)", true });

    for (const auto& device : juce::MidiOutput::getAvailableDevices())
    {
        // Our own virtual port shows up in the system list too; don't list it twice.
        if (virtualOutput != nullptr && device.identifier == virtualOutput->getIdentifier())
            continue;

        ports.push_back ({ device.identifier, device.name, false });
    }

    return ports;
}

juce::String MidiOutputManager::displayName (const juce::String& portId) const
{
    for (const auto& port : availablePorts())
        if (port.id == portId)
            return port.name;

    return portId.isEmpty() ? juce::String ("No output") : juce::String ("Missing device");
}

juce::MidiOutput* MidiOutputManager::outputFor (const juce::String& portId)
{
    if (portId == virtualPortId)
        return virtualOutput.get();

    if (auto it = openOutputs.find (portId); it != openOutputs.end())
        return it->second.get();

    auto output = juce::MidiOutput::openDevice (portId);
    if (output == nullptr)
        return nullptr;

    auto* raw = output.get();
    openOutputs.emplace (portId, std::move (output));
    return raw;
}

bool MidiOutputManager::sendNow (const MidiDestination& destination, const juce::MidiMessage& message)
{
    if (auto* output = outputFor (juce::String (destination.portId)))
    {
        output->sendMessageNow (message);
        return true;
    }
    return false;
}

bool MidiOutputManager::sendAt (const MidiDestination& destination, const juce::MidiBuffer& messages,
                                double startMillisecondCounter, double ticksPerSecond)
{
    if (auto* output = outputFor (juce::String (destination.portId)))
    {
        output->startBackgroundThread(); // no-op if already running
        output->sendBlockOfMessages (messages, startMillisecondCounter, ticksPerSecond);
        return true;
    }
    return false;
}

void MidiOutputManager::sendTestNote (const MidiDestination& destination, int note)
{
    constexpr double msPerSecond = 1000.0;
    constexpr int gateMs = 300;

    // Timestamps in this buffer are milliseconds (we pass 1000 "samples" per second).
    juce::MidiBuffer buffer;
    buffer.addEvent (juce::MidiMessage::noteOn (destination.channel, note, std::uint8_t { 100 }), 0);
    buffer.addEvent (juce::MidiMessage::noteOff (destination.channel, note), gateMs);

    sendAt (destination, buffer, juce::Time::getMillisecondCounterHiRes(), msPerSecond);
}

void MidiOutputManager::panic()
{
    auto allOff = [] (juce::MidiOutput& output)
    {
        for (int channel = 1; channel <= 16; ++channel)
            output.sendMessageNow (juce::MidiMessage::allNotesOff (channel));
    };

    if (virtualOutput != nullptr)
        allOff (*virtualOutput);

    for (auto& [id, output] : openOutputs)
        allOff (*output);
}

void MidiOutputManager::handleDeviceListChange()
{
    // Close ports whose device disappeared (unplugged USB synth etc.). They are
    // reopened lazily by id if the device comes back.
    const auto devices = juce::MidiOutput::getAvailableDevices();

    std::erase_if (openOutputs, [&devices] (const auto& entry)
    {
        return std::none_of (devices.begin(), devices.end(),
                             [&entry] (const auto& d) { return d.identifier == entry.first; });
    });

    if (onPortsChanged)
        onPortsChanged();
}

} // namespace strata

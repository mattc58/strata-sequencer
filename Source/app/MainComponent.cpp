#include "app/MainComponent.h"

namespace strata
{

MainComponent::MainComponent()
{
    // A starter song: eight layers on Strata's virtual port (or the first
    // hardware port where there is no virtual port), channels 1-8.
    const auto ports = midiOutputs.availablePorts();
    const auto defaultPort = ports.empty() ? std::string {} : ports.front().id.toStdString();
    constexpr std::array modes { LayerModeKind::Standard, LayerModeKind::Chord,
                                 LayerModeKind::Arpeggio, LayerModeKind::Generative };

    for (std::size_t i = 0; i < numDefaultLayers; ++i)
    {
        Layer layer;
        layer.name = "Layer " + std::to_string (i + 1);
        layer.destination = { defaultPort, static_cast<int> (i) + 1 };
        layer.mode = modes[i % modes.size()];
        song.layers.push_back (std::move (layer));
    }

    // --- Top bar -----------------------------------------------------------
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    addAndMakeVisible (titleLabel);

    playButton.setClickingTogglesState (true);
    playButton.setTooltip ("Preview only: animates the playhead. The engine is not wired up yet.");
    playButton.onClick = [this] { togglePreviewPlayback(); };
    addAndMakeVisible (playButton);

    tempoLabel.setText (juce::String (song.bpm, 0) + " BPM", juce::dontSendNotification);
    addAndMakeVisible (tempoLabel);

    addAndMakeVisible (viewLabel);
    showAllButton.onClick = [this]
    {
        for (auto& toggle : layerToggles)
            toggle.setToggleState (true, juce::dontSendNotification);
        updateVisibleLayers();
    };
    addAndMakeVisible (showAllButton);

    for (std::size_t i = 0; i < layerToggles.size(); ++i)
    {
        auto& toggle = layerToggles[i];
        toggle.setButtonText (juce::String (i + 1));
        toggle.setClickingTogglesState (true);
        toggle.setToggleState (true, juce::dontSendNotification);
        toggle.onClick = [this] { updateVisibleLayers(); };
        addAndMakeVisible (toggle);
    }

    themeButton.onClick = [this] { applyTheme (theme.name == "Night" ? Theme::paper() : Theme::night()); };
    addAndMakeVisible (themeButton);

    panicButton.setTooltip ("Send All Notes Off on every channel of every open output");
    panicButton.onClick = [this] { midiOutputs.panic(); };
    addAndMakeVisible (panicButton);

    // --- Grid --------------------------------------------------------------
    grid.describeDestination = [this] (const Layer& layer)
    {
        return midiOutputs.displayName (juce::String (layer.destination.portId))
             + "  ·  ch " + juce::String (layer.destination.channel);
    };
    grid.onLayerSelected = [this] (std::size_t index) { selectLayer (index); };
    addAndMakeVisible (grid);

    // --- Inspector ---------------------------------------------------------
    inspectorTitle.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    addAndMakeVisible (inspectorTitle);
    addAndMakeVisible (outputLabel);
    addAndMakeVisible (outputBox);
    addAndMakeVisible (channelLabel);
    addAndMakeVisible (channelBox);
    addAndMakeVisible (testNoteButton);

    for (int channel = 1; channel <= 16; ++channel)
        channelBox.addItem (juce::String (channel), channel);

    outputBox.onChange = [this]
    {
        const auto index = outputBox.getSelectedItemIndex();
        if (index >= 0 && static_cast<std::size_t> (index) < outputChoices.size())
        {
            selectedLayer().destination.portId = outputChoices[static_cast<std::size_t> (index)].id.toStdString();
            grid.repaint();
        }
    };
    channelBox.onChange = [this]
    {
        selectedLayer().destination.channel = channelBox.getSelectedId();
        grid.repaint();
    };
    testNoteButton.onClick = [this] { midiOutputs.sendTestNote (selectedLayer().destination); };

    midiOutputs.onPortsChanged = [this]
    {
        refreshOutputChoices();
        grid.repaint();
    };

    refreshOutputChoices();
    updateVisibleLayers();
    selectLayer (0);
    applyTheme (theme);

    setSize (1200, 760);
}

MainComponent::~MainComponent()
{
    setLookAndFeel (nullptr);
}

void MainComponent::applyTheme (const Theme& newTheme)
{
    theme = newTheme;
    theme.applyTo (lookAndFeel);
    setLookAndFeel (&lookAndFeel);

    grid.setTheme (theme);
    themeButton.setButtonText ("Theme: " + theme.name);
    titleLabel.setColour (juce::Label::textColourId, theme.accent);

    // Each layer toggle wears its layer's colour when on.
    for (std::size_t i = 0; i < layerToggles.size(); ++i)
    {
        layerToggles[i].setColour (juce::TextButton::buttonOnColourId, theme.layerColour (i));
        layerToggles[i].setColour (juce::TextButton::textColourOnId, theme.background);
    }

    repaint();
}

void MainComponent::updateVisibleLayers()
{
    std::vector<std::size_t> visible;
    for (std::size_t i = 0; i < layerToggles.size() && i < song.layers.size(); ++i)
        if (layerToggles[i].getToggleState())
            visible.push_back (i);

    grid.setVisibleLayers (std::move (visible));
}

void MainComponent::selectLayer (std::size_t layerIndex)
{
    selectedLayerIndex = layerIndex;
    grid.setSelectedLayer (layerIndex);
    refreshInspector();
}

void MainComponent::refreshOutputChoices()
{
    outputChoices = midiOutputs.availablePorts();
    refreshInspector();
}

void MainComponent::refreshInspector()
{
    const auto& layer = selectedLayer();
    inspectorTitle.setText (juce::String (layer.name), juce::dontSendNotification);
    inspectorTitle.setColour (juce::Label::textColourId, theme.layerColour (selectedLayerIndex));

    outputBox.clear (juce::dontSendNotification);
    int selectedIndex = -1;
    for (std::size_t i = 0; i < outputChoices.size(); ++i)
    {
        outputBox.addItem (outputChoices[i].name, static_cast<int> (i) + 1);
        if (outputChoices[i].id.toStdString() == layer.destination.portId)
            selectedIndex = static_cast<int> (i);
    }

    outputBox.setTextWhenNothingSelected (layer.destination.portId.empty() ? "Choose an output" : "Missing device");
    outputBox.setTextWhenNoChoicesAvailable ("No MIDI outputs found");
    outputBox.setSelectedItemIndex (selectedIndex, juce::dontSendNotification);
    channelBox.setSelectedId (layer.destination.channel, juce::dontSendNotification);
}

void MainComponent::togglePreviewPlayback()
{
    // UI preview only, so the grid can be seen moving. Real playback belongs to
    // the scheduler + Clock + Sequencer (TODO(Matt)), not to a GUI timer.
    if (playButton.getToggleState())
    {
        previewStep = 0;
        const auto sixteenthMs = 60'000.0 / song.bpm / 4.0;
        startTimer (juce::roundToInt (sixteenthMs));
        playButton.setButtonText ("Stop");
        grid.setPlayheadStep (previewStep);

        if (playbackEngine.isTimerRunning())
            playbackEngine.stopTimer();
        playbackEngine.startTimer(1);
    }
    else
    {
        stopTimer();

        if (playbackEngine.isTimerRunning())
            playbackEngine.stopTimer();

        playButton.setButtonText ("Play");
        grid.setPlayheadStep (std::nullopt);
    }
}

void MainComponent::timerCallback()
{
    grid.setPlayheadStep (++previewStep);
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (theme.background);

    // Panels behind the top bar and inspector.
    g.setColour (theme.panel);
    g.fillRect (getLocalBounds().removeFromTop (52));
    g.fillRect (getLocalBounds().removeFromBottom (56));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    auto top = area.removeFromTop (52).reduced (12, 10);
    titleLabel.setBounds (top.removeFromLeft (110));
    playButton.setBounds (top.removeFromLeft (72));
    top.removeFromLeft (8);
    tempoLabel.setBounds (top.removeFromLeft (80));

    panicButton.setBounds (top.removeFromRight (64));
    top.removeFromRight (8);
    themeButton.setBounds (top.removeFromRight (120));
    top.removeFromRight (24);

    for (auto it = layerToggles.rbegin(); it != layerToggles.rend(); ++it)
    {
        it->setBounds (top.removeFromRight (32));
        top.removeFromRight (4);
    }
    showAllButton.setBounds (top.removeFromRight (40));
    top.removeFromRight (4);
    viewLabel.setBounds (top.removeFromRight (44));

    auto bottom = area.removeFromBottom (56).reduced (12, 12);
    inspectorTitle.setBounds (bottom.removeFromLeft (150));
    outputLabel.setBounds (bottom.removeFromLeft (56));
    outputBox.setBounds (bottom.removeFromLeft (280));
    bottom.removeFromLeft (16);
    channelLabel.setBounds (bottom.removeFromLeft (64));
    channelBox.setBounds (bottom.removeFromLeft (70));
    bottom.removeFromLeft (16);
    testNoteButton.setBounds (bottom.removeFromLeft (100));

    grid.setBounds (area);
}

} // namespace strata

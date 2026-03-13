#include "PluginProcessor.h"
#include "PluginEditor.h"

AIVSTAudioProcessorEditor::AIVSTAudioProcessorEditor(AIVSTAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&customLookAndFeel);

    generationPanel = std::make_unique<GenerationPanel>(audioProcessor);
    stemPanel = std::make_unique<StemSeparationPanel>(audioProcessor);
    mixPanel = std::make_unique<MixAnalysisPanel>(audioProcessor);
    studioPanel = std::make_unique<StudioPanel>(audioProcessor);

    tabbedComponent.addTab("Generate", customLookAndFeel.surfaceColour, generationPanel.get(), false);
    tabbedComponent.addTab("Stems", customLookAndFeel.surfaceColour, stemPanel.get(), false);
    tabbedComponent.addTab("Mix", customLookAndFeel.surfaceColour, mixPanel.get(), false);
    tabbedComponent.addTab("Studio", customLookAndFeel.surfaceColour, studioPanel.get(), false);

    addAndMakeVisible(tabbedComponent);

    titleLabel.setText("AI VST", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(24.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, customLookAndFeel.textColour);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    versionLabel.setText("v1.0", juce::dontSendNotification);
    versionLabel.setFont(juce::Font(12.0f));
    versionLabel.setColour(juce::Label::textColourId, customLookAndFeel.dimTextColour);
    versionLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(versionLabel);

    statusLabel.setColour(juce::Label::textColourId, customLookAndFeel.dimTextColour);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setFont(juce::Font(12.0f));
    statusLabel.setText("Connecting to API...", juce::dontSendNotification);
    addAndMakeVisible(statusLabel);

    connectionStatusLabel.setColour(juce::Label::textColourId, customLookAndFeel.dimTextColour);
    connectionStatusLabel.setJustificationType(juce::Justification::centredRight);
    connectionStatusLabel.setFont(juce::Font(12.0f, juce::Font::bold));
    addAndMakeVisible(connectionStatusLabel);

    retryButton.onClick = [this]() { updateConnectionStatus(); };
    retryButton.setVisible(false);
    addAndMakeVisible(retryButton);

    audioProcessor.onStatusUpdate = [this](const juce::String& status)
    {
        juce::MessageManager::callAsync([this, status]()
        {
            statusLabel.setText(status, juce::dontSendNotification);
        });
    };

    setUIEnabled(false);
    updateConnectionStatus();
    startTimer(10000);

    setSize(900, 650);
    setResizable(true, true);
    setResizeLimits(700, 500, 1920, 1080);
}

AIVSTAudioProcessorEditor::~AIVSTAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
    stopTimer();
    audioProcessor.onStatusUpdate = nullptr;
}

void AIVSTAudioProcessorEditor::drawHeader(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto headerGradient = juce::ColourGradient(
        customLookAndFeel.surfaceColour.brighter(0.1f), 0.0f, static_cast<float>(bounds.getY()),
        customLookAndFeel.backgroundColour, 0.0f, static_cast<float>(bounds.getBottom()),
        false);

    g.setGradientFill(headerGradient);
    g.fillRect(bounds);

    auto logoArea = bounds.removeFromLeft(60).reduced(12);
    auto logoGradient = juce::ColourGradient(
        customLookAndFeel.primaryColour, logoArea.toFloat().getCentreX(), logoArea.toFloat().getY(),
        customLookAndFeel.accentColour, logoArea.toFloat().getCentreX(), logoArea.toFloat().getBottom(),
        false);

    g.setGradientFill(logoGradient);
    g.fillRoundedRectangle(logoArea.toFloat(), 8.0f);

    g.setColour(customLookAndFeel.textColour);
    g.setFont(juce::Font(20.0f, juce::Font::bold));
    g.drawText("AI", logoArea, juce::Justification::centred, false);

    g.setColour(customLookAndFeel.surfaceColour.brighter(0.2f));
    g.drawLine(0.0f, static_cast<float>(bounds.getBottom()), static_cast<float>(getWidth()), static_cast<float>(bounds.getBottom()), 1.0f);
}

void AIVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(customLookAndFeel.backgroundColour);

    auto bounds = getLocalBounds();
    auto headerBounds = bounds.removeFromTop(60);
    drawHeader(g, headerBounds);

    auto footerBounds = juce::Rectangle<int>(0, getHeight() - 36, getWidth(), 36);
    auto footerGradient = juce::ColourGradient(
        customLookAndFeel.backgroundColour, 0.0f, static_cast<float>(footerBounds.getY()),
        customLookAndFeel.surfaceColour.darker(0.2f), 0.0f, static_cast<float>(footerBounds.getBottom()),
        false);

    g.setGradientFill(footerGradient);
    g.fillRect(footerBounds);

    g.setColour(customLookAndFeel.surfaceColour.brighter(0.1f));
    g.drawLine(0.0f, static_cast<float>(footerBounds.getY()), static_cast<float>(getWidth()), static_cast<float>(footerBounds.getY()), 1.0f);

    auto glowGradient = juce::ColourGradient(
        customLookAndFeel.primaryColour.withAlpha(0.15f), static_cast<float>(getWidth()) * 0.5f, 0.0f,
        juce::Colours::transparentBlack, static_cast<float>(getWidth()) * 0.5f, 200.0f,
        false);

    g.setGradientFill(glowGradient);
    g.fillRect(0, 0, getWidth(), 200);
}

void AIVSTAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();

    auto header = bounds.removeFromTop(60);
    header.removeFromLeft(70);
    titleLabel.setBounds(header.removeFromLeft(100).reduced(0, 15));
    versionLabel.setBounds(header.removeFromLeft(50).reduced(0, 22).translated(0, 5));

    auto footer = bounds.removeFromBottom(36);
    statusLabel.setBounds(footer.removeFromLeft(getWidth() / 3).reduced(15, 8));

    auto rightArea = footer;
    if (retryButton.isVisible())
    {
        retryButton.setBounds(rightArea.removeFromRight(80).reduced(8, 6));
    }
    connectionStatusLabel.setBounds(rightArea.reduced(15, 8));

    tabbedComponent.setBounds(bounds);
}

void AIVSTAudioProcessorEditor::updateConnectionStatus()
{
    connectionStatusLabel.setText("Connecting...", juce::dontSendNotification);
    connectionStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xfffbbf24));
    retryButton.setVisible(false);
    resized();

    audioProcessor.getApiClient().testConnection([this](bool connected)
    {
        juce::MessageManager::callAsync([this, connected]()
        {
            apiConnected = connected;
            setUIEnabled(connected);

            if (connected)
            {
                connectionStatusLabel.setText("Connected", juce::dontSendNotification);
                connectionStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff4ade80));
                statusLabel.setText("Ready", juce::dontSendNotification);
                retryButton.setVisible(false);
            }
            else
            {
                connectionStatusLabel.setText("Disconnected", juce::dontSendNotification);
                connectionStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff87171));
                statusLabel.setText("API unavailable. Start services and retry.", juce::dontSendNotification);
                retryButton.setVisible(true);
            }
            resized();
        });
    });
}

void AIVSTAudioProcessorEditor::setUIEnabled(bool enabled)
{
    // Keep Studio usable offline so playback/editing can still be tested without API.
    tabbedComponent.setEnabled(true);
    tabbedComponent.setAlpha(1.0f);

    if (generationPanel != nullptr)
        generationPanel->setEnabled(enabled);
    if (stemPanel != nullptr)
        stemPanel->setEnabled(enabled);
    if (mixPanel != nullptr)
        mixPanel->setEnabled(enabled);
    if (studioPanel != nullptr)
        studioPanel->setEnabled(true);
}

void AIVSTAudioProcessorEditor::timerCallback()
{
    if (!apiConnected)
    {
        updateConnectionStatus();
    }
}

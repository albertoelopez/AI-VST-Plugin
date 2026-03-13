#include "StudioPanel.h"
#include <algorithm>
#include <cmath>

StudioPanel::StudioPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    formatManager.registerBasicFormats();

    headerLabel.setText("Studio", juce::dontSendNotification);
    headerLabel.setFont(juce::Font(20.0f, juce::Font::bold));
    headerLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff8fafc));
    addAndMakeVisible(headerLabel);

    statusLabel.setText("Load generated or recorded audio to preview and edit.", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff94a3b8));
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

    outputMeterLabel.setText("Output RMS: 0.0000", juce::dontSendNotification);
    outputMeterLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7dd3fc));
    outputMeterLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(outputMeterLabel);

    addAndMakeVisible(loadGeneratedButton);
    addAndMakeVisible(refreshGeneratedButton);
    addAndMakeVisible(loadRecordingButton);
    addAndMakeVisible(testToneButton);
    addAndMakeVisible(playPauseButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(normalizeButton);
    addAndMakeVisible(reverseButton);

    loadGeneratedButton.onClick = [this]() { loadGeneratedAudio(); };
    refreshGeneratedButton.onClick = [this]() { refreshGeneratedSources(); };
    loadRecordingButton.onClick = [this]() { loadRecordedAudio(); };
    testToneButton.onClick = [this]() { generateTestTone(); };
    playPauseButton.onClick = [this]() { togglePlayPause(); };
    stopButton.onClick = [this]() { stopPlayback(); };
    normalizeButton.onClick = [this]() { normalizeAudio(); };
    reverseButton.onClick = [this]() { reverseAudio(); };

    playPauseButton.setEnabled(false);
    stopButton.setEnabled(false);
    normalizeButton.setEnabled(false);
    reverseButton.setEnabled(false);

    gainLabel.setText("Gain", juce::dontSendNotification);
    gainLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    addAndMakeVisible(gainLabel);

    generatedSourceLabel.setText("Generated Source", juce::dontSendNotification);
    generatedSourceLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    addAndMakeVisible(generatedSourceLabel);

    generatedSourceSelector.setTextWhenNothingSelected("Choose generated item...");
    addAndMakeVisible(generatedSourceSelector);

    gainSlider.setRange(0.0, 2.0, 0.01);
    gainSlider.setValue(1.0);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 20);
    gainSlider.onValueChange = [this]() { audioProcessor.setGeneratedPlaybackGain(static_cast<float>(gainSlider.getValue())); };
    addAndMakeVisible(gainSlider);

    positionLabel.setText("Position", juce::dontSendNotification);
    positionLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    addAndMakeVisible(positionLabel);

    positionSlider.setRange(0.0, 1.0, 0.01);
    positionSlider.setValue(0.0);
    positionSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    positionSlider.onDragEnd = [this]() { audioProcessor.setGeneratedPlaybackPositionSeconds(positionSlider.getValue()); };
    addAndMakeVisible(positionSlider);

    refreshGeneratedSources();
    startTimer(100);
}

StudioPanel::~StudioPanel()
{
    stopTimer();
    stopPlayback();
}

void StudioPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f0f1a));

    auto glow = juce::ColourGradient(
        juce::Colour(0xff22d3ee).withAlpha(0.07f), static_cast<float>(getWidth()) * 0.5f, 0.0f,
        juce::Colours::transparentBlack, static_cast<float>(getWidth()) * 0.5f, 180.0f, false);
    g.setGradientFill(glow);
    g.fillRect(getLocalBounds());
}

void StudioPanel::resized()
{
    auto bounds = getLocalBounds().reduced(16);

    headerLabel.setBounds(bounds.removeFromTop(30));
    bounds.removeFromTop(4);
    auto statusRow = bounds.removeFromTop(24);
    statusLabel.setBounds(statusRow.removeFromLeft(statusRow.getWidth() - 180));
    outputMeterLabel.setBounds(statusRow);
    bounds.removeFromTop(10);

    auto row1 = bounds.removeFromTop(32);
    loadGeneratedButton.setBounds(row1.removeFromLeft(160));
    row1.removeFromLeft(8);
    refreshGeneratedButton.setBounds(row1.removeFromLeft(120));
    row1.removeFromLeft(8);
    loadRecordingButton.setBounds(row1.removeFromLeft(160));
    row1.removeFromLeft(8);
    testToneButton.setBounds(row1.removeFromLeft(120));
    row1.removeFromLeft(8);
    normalizeButton.setBounds(row1.removeFromLeft(120));
    row1.removeFromLeft(8);
    reverseButton.setBounds(row1.removeFromLeft(120));

    bounds.removeFromTop(10);

    auto sourceRow = bounds.removeFromTop(26);
    generatedSourceLabel.setBounds(sourceRow.removeFromLeft(130));
    generatedSourceSelector.setBounds(sourceRow.removeFromLeft(420));

    bounds.removeFromTop(10);

    auto row2 = bounds.removeFromTop(32);
    playPauseButton.setBounds(row2.removeFromLeft(120));
    row2.removeFromLeft(8);
    stopButton.setBounds(row2.removeFromLeft(120));
    row2.removeFromLeft(16);
    gainLabel.setBounds(row2.removeFromLeft(40));
    gainSlider.setBounds(row2.removeFromLeft(260));

    bounds.removeFromTop(14);
    positionLabel.setBounds(bounds.removeFromTop(18));
    bounds.removeFromTop(4);
    positionSlider.setBounds(bounds.removeFromTop(20));
}

void StudioPanel::loadGeneratedAudio()
{
    auto selectedId = generatedSourceSelector.getSelectedId();
    if (selectedId <= 0)
        selectedId = 1;

    auto& generated = audioProcessor.getGeneratedBuffer();
    if (selectedId == 1 && generated.getNumSamples() > 0)
    {
        workingBuffer = generated;
        if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
        {
            statusLabel.setText("Failed to load generated audio.", juce::dontSendNotification);
            return;
        }

        statusLabel.setText("Generated audio loaded.", juce::dontSendNotification);
        return;
    }

    int historyIndex = selectedId - 2; // 1 is in-memory item
    if (historyIndex < 0 || historyIndex >= static_cast<int>(generatedHistoryItems.size()))
    {
        refreshGeneratedSources();
        historyIndex = 0;
    }

    if (historyIndex < 0 || historyIndex >= static_cast<int>(generatedHistoryItems.size()))
    {
        statusLabel.setText("No generated audio available yet.", juce::dontSendNotification);
        return;
    }

    const auto& item = generatedHistoryItems[static_cast<size_t>(historyIndex)];
    if (item.outputUrl.isEmpty())
    {
        statusLabel.setText("Selected history item has no output URL.", juce::dontSendNotification);
        return;
    }

    juce::String resolvedUrl = item.outputUrl;
    if (resolvedUrl.startsWithChar('/'))
    {
        auto endpoint = audioProcessor.getApiClient().getEndpoint();
        auto baseUrl = endpoint.upToFirstOccurrenceOf("/api", false, false);
        resolvedUrl = baseUrl + resolvedUrl;
    }

    auto inputStream = juce::URL(resolvedUrl).createInputStream(
        juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs(15000));

    if (inputStream == nullptr)
    {
        statusLabel.setText("Could not download selected generated audio.", juce::dontSendNotification);
        return;
    }

    auto* reader = formatManager.createReaderFor(std::move(inputStream));
    if (reader == nullptr)
    {
        statusLabel.setText("Downloaded file is not a supported audio format.", juce::dontSendNotification);
        return;
    }

    workingBuffer.setSize(static_cast<int>(reader->numChannels),
                          static_cast<int>(reader->lengthInSamples));
    reader->read(&workingBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
    delete reader;

    if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
    {
        statusLabel.setText("Loaded history audio, but preview failed.", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Loaded selected generated audio from history.", juce::dontSendNotification);
}

void StudioPanel::loadRecordedAudio()
{
    auto& recorded = audioProcessor.getRecordedBuffer();
    if (recorded.getNumSamples() <= 0)
    {
        statusLabel.setText("No recorded audio available yet.", juce::dontSendNotification);
        return;
    }

    workingBuffer = recorded;
    if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
    {
        statusLabel.setText("Failed to load recorded audio.", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Recorded audio loaded.", juce::dontSendNotification);
}

void StudioPanel::generateTestTone()
{
    constexpr double toneLengthSeconds = 2.0;
    constexpr double frequencyHz = 440.0;
    constexpr float amplitude = 0.2f;
    const double sampleRate = 44100.0;
    const int numSamples = static_cast<int>(toneLengthSeconds * sampleRate);

    workingBuffer.setSize(2, numSamples);
    for (int ch = 0; ch < workingBuffer.getNumChannels(); ++ch)
    {
        auto* data = workingBuffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const auto phase = static_cast<float>(juce::MathConstants<double>::twoPi * frequencyHz
                * static_cast<double>(i) / sampleRate);
            data[i] = amplitude * std::sin(phase);
        }
    }

    if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
    {
        statusLabel.setText("Failed to create test tone.", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Test tone loaded. Press Play to verify output.", juce::dontSendNotification);
}

void StudioPanel::togglePlayPause()
{
    if (!audioProcessor.hasGeneratedAudio())
        return;

    if (audioProcessor.isGeneratedPlaybackActive())
    {
        audioProcessor.stopGeneratedPlayback();
        playPauseButton.setButtonText("Play");
        statusLabel.setText("Paused.", juce::dontSendNotification);
    }
    else
    {
        audioProcessor.startGeneratedPlayback();
        playPauseButton.setButtonText("Pause");
        statusLabel.setText("Playing...", juce::dontSendNotification);
    }
}

void StudioPanel::stopPlayback()
{
    audioProcessor.stopGeneratedPlayback();
    audioProcessor.setGeneratedPlaybackPositionSeconds(0.0);
    playPauseButton.setButtonText("Play");
}

void StudioPanel::normalizeAudio()
{
    if (workingBuffer.getNumSamples() <= 0)
        return;

    float peak = 0.0f;
    for (int ch = 0; ch < workingBuffer.getNumChannels(); ++ch)
    {
        const auto* data = workingBuffer.getReadPointer(ch);
        for (int i = 0; i < workingBuffer.getNumSamples(); ++i)
            peak = juce::jmax(peak, std::abs(data[i]));
    }

    if (peak <= 0.0f)
    {
        statusLabel.setText("Cannot normalize silent audio.", juce::dontSendNotification);
        return;
    }

    const float gain = 0.98f / peak;
    workingBuffer.applyGain(gain);

    if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
    {
        statusLabel.setText("Normalize applied, but preview reload failed.", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Normalized audio.", juce::dontSendNotification);
}

void StudioPanel::reverseAudio()
{
    if (workingBuffer.getNumSamples() <= 0)
        return;

    for (int ch = 0; ch < workingBuffer.getNumChannels(); ++ch)
    {
        auto* data = workingBuffer.getWritePointer(ch);
        std::reverse(data, data + workingBuffer.getNumSamples());
    }

    if (!writeWorkingBufferToTempFile() || !loadPreviewFile())
    {
        statusLabel.setText("Reverse applied, but preview reload failed.", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Reversed audio.", juce::dontSendNotification);
}

bool StudioPanel::writeWorkingBufferToTempFile()
{
    if (workingBuffer.getNumSamples() <= 0)
        return false;

    previewFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getChildFile("aivst_studio_preview.wav");
    previewFile.deleteFile();

    auto stream = std::unique_ptr<juce::FileOutputStream>(previewFile.createOutputStream());
    if (stream == nullptr)
        return false;

    juce::WavAudioFormat wav;
    auto writer = std::unique_ptr<juce::AudioFormatWriter>(
        wav.createWriterFor(stream.get(), 44100.0, static_cast<unsigned int>(workingBuffer.getNumChannels()), 24, {}, 0)
    );

    if (writer == nullptr)
        return false;

    stream.release();
    return writer->writeFromAudioSampleBuffer(workingBuffer, 0, workingBuffer.getNumSamples());
}

bool StudioPanel::loadPreviewFile()
{
    if (!previewFile.existsAsFile())
        return false;

    auto inputStream = std::unique_ptr<juce::FileInputStream>(previewFile.createInputStream());
    if (inputStream == nullptr)
        return false;

    auto* reader = formatManager.createReaderFor(std::move(inputStream));
    if (reader == nullptr)
        return false;

    auto loadedBuffer = juce::AudioBuffer<float>(
        static_cast<int>(reader->numChannels),
        static_cast<int>(reader->lengthInSamples));
    reader->read(&loadedBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
    delete reader;

    audioProcessor.getGeneratedBuffer() = loadedBuffer;
    audioProcessor.stopGeneratedPlayback();
    audioProcessor.setGeneratedPlaybackPositionSeconds(0.0);
    audioProcessor.startGeneratedPlayback();
    audioProcessor.stopGeneratedPlayback();

    audioProcessor.setGeneratedPlaybackGain(static_cast<float>(gainSlider.getValue()));

    positionSlider.setRange(0.0, juce::jmax(1.0, audioProcessor.getGeneratedPlaybackLengthSeconds()), 0.01);
    positionSlider.setValue(0.0, juce::dontSendNotification);

    playPauseButton.setEnabled(true);
    stopButton.setEnabled(true);
    normalizeButton.setEnabled(true);
    reverseButton.setEnabled(true);

    return true;
}

void StudioPanel::timerCallback()
{
    if (!audioProcessor.hasGeneratedAudio())
        return;

    outputMeterLabel.setText("Output RMS: " + juce::String(audioProcessor.getLastOutputRms(), 4), juce::dontSendNotification);

    if (!positionSlider.isMouseButtonDown())
        positionSlider.setValue(audioProcessor.getGeneratedPlaybackPositionSeconds(), juce::dontSendNotification);

    if (audioProcessor.getGeneratedPlaybackPositionSeconds() <= 0.0 && !audioProcessor.isGeneratedPlaybackActive())
    {
        playPauseButton.setButtonText("Play");
    }
}

void StudioPanel::refreshGeneratedSources()
{
    generatedSourceSelector.clear(juce::dontSendNotification);
    generatedHistoryItems.clear();

    generatedSourceSelector.addItem("Current session generated buffer", 1);

    auto items = audioProcessor.getHistoryManager().getItemsByType(HistoryItemType::Generation);
    int itemId = 2;
    for (const auto& item : items)
    {
        if (item.outputUrl.isEmpty())
            continue;

        auto label = item.timestamp.formatted("%m/%d %H:%M") + " - "
            + item.prompt.substring(0, 36) + (item.prompt.length() > 36 ? "..." : "");
        generatedSourceSelector.addItem(label, itemId++);
        generatedHistoryItems.push_back(item);
    }

    generatedSourceSelector.setSelectedId(1, juce::dontSendNotification);
}

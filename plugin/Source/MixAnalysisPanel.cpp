#include "MixAnalysisPanel.h"

MixAnalysisPanel::MixAnalysisPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    setupUI();
    applyDarkTheme();
}

MixAnalysisPanel::~MixAnalysisPanel()
{
    stopTimer();
}

void MixAnalysisPanel::setupUI()
{
    dropZoneLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(dropZoneLabel);

    browseButton.onClick = [this]() { onBrowseClicked(); };
    addAndMakeVisible(browseButton);

    analyzeButton.onClick = [this]() { onAnalyzeClicked(); };
    analyzeButton.setEnabled(false);
    addAndMakeVisible(analyzeButton);

    addAndMakeVisible(loudnessLabel);
    loudnessValue.setText("--.-- LUFS", juce::dontSendNotification);
    addAndMakeVisible(loudnessValue);
    loudnessMeter.setRange(-60.0, 0.0);
    loudnessMeter.setValue(-14.0);
    loudnessMeter.setSliderStyle(juce::Slider::LinearBar);
    loudnessMeter.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    loudnessMeter.setEnabled(false);
    addAndMakeVisible(loudnessMeter);

    addAndMakeVisible(dynamicRangeLabel);
    dynamicRangeValue.setText("-- dB", juce::dontSendNotification);
    addAndMakeVisible(dynamicRangeValue);
    dynamicRangeMeter.setRange(0.0, 20.0);
    dynamicRangeMeter.setValue(8.0);
    dynamicRangeMeter.setSliderStyle(juce::Slider::LinearBar);
    dynamicRangeMeter.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    dynamicRangeMeter.setEnabled(false);
    addAndMakeVisible(dynamicRangeMeter);

    addAndMakeVisible(stereoWidthLabel);
    stereoWidthValue.setText("--%", juce::dontSendNotification);
    addAndMakeVisible(stereoWidthValue);
    stereoWidthMeter.setRange(0.0, 1.0);
    stereoWidthMeter.setValue(0.5);
    stereoWidthMeter.setSliderStyle(juce::Slider::LinearBar);
    stereoWidthMeter.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    stereoWidthMeter.setEnabled(false);
    addAndMakeVisible(stereoWidthMeter);

    addAndMakeVisible(enhancementsLabel);

    eqToggle.setToggleState(true, juce::dontSendNotification);
    compressionToggle.setToggleState(true, juce::dontSendNotification);
    stereoToggle.setToggleState(true, juce::dontSendNotification);
    addAndMakeVisible(eqToggle);
    addAndMakeVisible(compressionToggle);
    addAndMakeVisible(stereoToggle);

    applyButton.onClick = [this]() { onApplyClicked(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(applyButton);

    downloadButton.onClick = [this]() { onDownloadClicked(); };
    downloadButton.setEnabled(false);
    addAndMakeVisible(downloadButton);

    progressBar.setPercentageDisplay(true);
    addAndMakeVisible(progressBar);

    statusLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(statusLabel);
}

void MixAnalysisPanel::applyDarkTheme()
{
    auto textColour = juce::Colour(0xfff8fafc);
    auto dimTextColour = juce::Colour(0xff94a3b8);
    auto primaryColour = juce::Colour(0xff6366f1);
    auto accentColour = juce::Colour(0xff22d3ee);

    dropZoneLabel.setColour(juce::Label::textColourId, dimTextColour);
    statusLabel.setColour(juce::Label::textColourId, textColour);

    loudnessLabel.setColour(juce::Label::textColourId, textColour);
    loudnessValue.setColour(juce::Label::textColourId, accentColour);
    dynamicRangeLabel.setColour(juce::Label::textColourId, textColour);
    dynamicRangeValue.setColour(juce::Label::textColourId, accentColour);
    stereoWidthLabel.setColour(juce::Label::textColourId, textColour);
    stereoWidthValue.setColour(juce::Label::textColourId, accentColour);

    enhancementsLabel.setColour(juce::Label::textColourId, textColour);
    eqToggle.setColour(juce::ToggleButton::textColourId, textColour);
    compressionToggle.setColour(juce::ToggleButton::textColourId, textColour);
    stereoToggle.setColour(juce::ToggleButton::textColourId, textColour);

    analyzeButton.setColour(juce::TextButton::buttonColourId, primaryColour);
    applyButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff8b5cf6));
    downloadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff10b981));
}

void MixAnalysisPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f0f1a));

    auto bounds = getLocalBounds().toFloat();
    auto glowGradient = juce::ColourGradient(
        juce::Colour(0xff22d3ee).withAlpha(0.08f), bounds.getCentreX(), 0.0f,
        juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getHeight() * 0.5f,
        false);

    g.setGradientFill(glowGradient);
    g.fillRect(bounds);

    auto dropZone = getLocalBounds().reduced(20).removeFromTop(80);

    if (isDragging)
    {
        auto gradient = juce::ColourGradient(
            juce::Colour(0xff6366f1).withAlpha(0.2f), dropZone.toFloat().getCentreX(), dropZone.toFloat().getY(),
            juce::Colour(0xff22d3ee).withAlpha(0.2f), dropZone.toFloat().getCentreX(), dropZone.toFloat().getBottom(),
            false);
        g.setGradientFill(gradient);
    }
    else
    {
        g.setColour(juce::Colour(0xff1a1a2e));
    }

    g.fillRoundedRectangle(dropZone.toFloat(), 12.0f);

    g.setColour(juce::Colour(0xff1a1a2e).brighter(0.2f));
    g.drawRoundedRectangle(dropZone.toFloat(), 12.0f, 1.5f);
}

void MixAnalysisPanel::resized()
{
    auto bounds = getLocalBounds().reduced(20);

    auto dropZone = bounds.removeFromTop(80);
    dropZoneLabel.setBounds(dropZone.reduced(10));

    bounds.removeFromTop(10);

    auto buttonRow = bounds.removeFromTop(35);
    browseButton.setBounds(buttonRow.removeFromLeft(buttonRow.getWidth() / 2 - 5));
    buttonRow.removeFromLeft(10);
    analyzeButton.setBounds(buttonRow);

    bounds.removeFromTop(20);

    auto metersArea = bounds.removeFromTop(120);

    auto loudnessRow = metersArea.removeFromTop(35);
    loudnessLabel.setBounds(loudnessRow.removeFromLeft(120));
    loudnessValue.setBounds(loudnessRow.removeFromRight(100));
    loudnessMeter.setBounds(loudnessRow.reduced(5, 5));

    metersArea.removeFromTop(5);

    auto drRow = metersArea.removeFromTop(35);
    dynamicRangeLabel.setBounds(drRow.removeFromLeft(120));
    dynamicRangeValue.setBounds(drRow.removeFromRight(100));
    dynamicRangeMeter.setBounds(drRow.reduced(5, 5));

    metersArea.removeFromTop(5);

    auto swRow = metersArea.removeFromTop(35);
    stereoWidthLabel.setBounds(swRow.removeFromLeft(120));
    stereoWidthValue.setBounds(swRow.removeFromRight(100));
    stereoWidthMeter.setBounds(swRow.reduced(5, 5));

    bounds.removeFromTop(15);

    enhancementsLabel.setBounds(bounds.removeFromTop(25));
    bounds.removeFromTop(5);

    auto toggleRow = bounds.removeFromTop(30);
    int toggleWidth = toggleRow.getWidth() / 3;
    eqToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
    compressionToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
    stereoToggle.setBounds(toggleRow);

    bounds.removeFromTop(15);

    auto actionRow = bounds.removeFromTop(35);
    applyButton.setBounds(actionRow.removeFromLeft(actionRow.getWidth() / 2 - 5));
    actionRow.removeFromLeft(10);
    downloadButton.setBounds(actionRow);

    bounds.removeFromTop(10);

    progressBar.setBounds(bounds.removeFromTop(20));
    bounds.removeFromTop(10);
    statusLabel.setBounds(bounds.removeFromTop(30));
}

bool MixAnalysisPanel::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& file : files)
    {
        if (file.endsWithIgnoreCase(".wav") ||
            file.endsWithIgnoreCase(".mp3") ||
            file.endsWithIgnoreCase(".flac") ||
            file.endsWithIgnoreCase(".aiff"))
        {
            return true;
        }
    }
    return false;
}

void MixAnalysisPanel::filesDropped(const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused(x, y);
    isDragging = false;

    for (const auto& filePath : files)
    {
        juce::File file(filePath);
        if (file.existsAsFile())
        {
            selectedFile = file;
            dropZoneLabel.setText("Selected: " + file.getFileName(), juce::dontSendNotification);
            analyzeButton.setEnabled(true);
            break;
        }
    }

    repaint();
}

void MixAnalysisPanel::onBrowseClicked()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Select an audio file",
        juce::File{},
        "*.wav;*.mp3;*.flac;*.aiff"
    );

    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                selectedFile = file;
                dropZoneLabel.setText("Selected: " + file.getFileName(), juce::dontSendNotification);
                analyzeButton.setEnabled(true);
            }
        });
}

void MixAnalysisPanel::onAnalyzeClicked()
{
    if (!selectedFile.existsAsFile() || isAnalyzing)
        return;

    isAnalyzing = true;
    analyzeButton.setEnabled(false);
    statusLabel.setText("Analyzing...", juce::dontSendNotification);

    audioProcessor.getApiClient().analyzeMix(selectedFile,
        [this](const MixAnalysisResult& result)
        {
            isAnalyzing = false;
            analyzeButton.setEnabled(true);

            if (result.success)
            {
                currentResult = result;
                updateMeters(result);
                applyButton.setEnabled(true);
                statusLabel.setText("Analysis complete! Select enhancements and click Apply.", juce::dontSendNotification);
            }
            else
            {
                statusLabel.setText("Error: " + result.error, juce::dontSendNotification);
            }
        });
}

void MixAnalysisPanel::onApplyClicked()
{
    if (!selectedFile.existsAsFile() || isProcessing)
        return;

    if (!eqToggle.getToggleState() && !compressionToggle.getToggleState() && !stereoToggle.getToggleState())
    {
        statusLabel.setText("Please select at least one enhancement", juce::dontSendNotification);
        return;
    }

    isProcessing = true;
    progress = 0.0;
    applyButton.setEnabled(false);
    downloadButton.setEnabled(false);
    statusLabel.setText("Processing audio...", juce::dontSendNotification);

    audioProcessor.getApiClient().processMix(
        selectedFile,
        eqToggle.getToggleState(),
        compressionToggle.getToggleState(),
        stereoToggle.getToggleState(),
        [this](const MixProcessResult& result)
        {
            if (result.success)
            {
                currentJobId = result.id;
                statusLabel.setText("Processing started...", juce::dontSendNotification);
                startTimer(1000);
            }
            else
            {
                isProcessing = false;
                applyButton.setEnabled(true);
                statusLabel.setText("Error: " + result.error, juce::dontSendNotification);
            }
        });
}

void MixAnalysisPanel::onDownloadClicked()
{
    if (processedAudioUrl.isEmpty())
    {
        statusLabel.setText("No processed audio available", juce::dontSendNotification);
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Save processed audio",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("processed_mix.wav"),
        "*.wav"
    );

    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File{})
            {
                downloadButton.setEnabled(false);
                statusLabel.setText("Downloading...", juce::dontSendNotification);

                audioProcessor.getApiClient().downloadFile(processedAudioUrl, file,
                    [this](bool success)
                    {
                        downloadButton.setEnabled(true);
                        if (success)
                            statusLabel.setText("Downloaded successfully!", juce::dontSendNotification);
                        else
                            statusLabel.setText("Download failed", juce::dontSendNotification);
                    });
            }
        });
}

void MixAnalysisPanel::updateMeters(const MixAnalysisResult& result)
{
    loudnessMeter.setValue(result.loudness);
    loudnessValue.setText(juce::String(result.loudness, 1) + " LUFS", juce::dontSendNotification);

    dynamicRangeMeter.setValue(result.dynamicRange);
    dynamicRangeValue.setText(juce::String(result.dynamicRange, 1) + " dB", juce::dontSendNotification);

    stereoWidthMeter.setValue(result.stereoWidth);
    stereoWidthValue.setText(juce::String(static_cast<int>(result.stereoWidth * 100)) + "%", juce::dontSendNotification);
}

void MixAnalysisPanel::timerCallback()
{
    pollProcessingStatus();
}

void MixAnalysisPanel::pollProcessingStatus()
{
    if (currentJobId.isEmpty())
        return;

    audioProcessor.getApiClient().getMixProcessStatus(currentJobId,
        [this](const MixProcessResult& result)
        {
            if (result.outputUrl.isNotEmpty())
            {
                stopTimer();
                isProcessing = false;
                progress = 1.0;
                processedAudioUrl = result.outputUrl;
                applyButton.setEnabled(true);
                downloadButton.setEnabled(true);
                statusLabel.setText("Processing complete! Click Download to save.", juce::dontSendNotification);
            }
            else if (!result.success && result.error.isNotEmpty())
            {
                stopTimer();
                isProcessing = false;
                progress = 0.0;
                applyButton.setEnabled(true);
                statusLabel.setText("Failed: " + result.error, juce::dontSendNotification);
            }
            else
            {
                progress = static_cast<double>(result.progress);
                statusLabel.setText("Processing... " + juce::String(static_cast<int>(progress * 100)) + "%", juce::dontSendNotification);
            }
        });
}

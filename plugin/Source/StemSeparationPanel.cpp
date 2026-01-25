#include "StemSeparationPanel.h"
#include <vector>

StemSeparationPanel::StemSeparationPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    setupUI();
    applyDarkTheme();
}

StemSeparationPanel::~StemSeparationPanel()
{
    stopTimer();
}

void StemSeparationPanel::setupUI()
{
    dropZoneLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(dropZoneLabel);

    browseButton.onClick = [this]() { onBrowseClicked(); };
    addAndMakeVisible(browseButton);

    recordButton.onClick = [this]() { onRecordClicked(); };
    addAndMakeVisible(recordButton);

    separateButton.onClick = [this]() { onSeparateClicked(); };
    separateButton.setEnabled(false);
    addAndMakeVisible(separateButton);

    vocalsToggle.setToggleState(true, juce::dontSendNotification);
    drumsToggle.setToggleState(true, juce::dontSendNotification);
    bassToggle.setToggleState(true, juce::dontSendNotification);
    melodyToggle.setToggleState(true, juce::dontSendNotification);
    otherToggle.setToggleState(true, juce::dontSendNotification);
    exportWavToggle.setToggleState(true, juce::dontSendNotification);
    exportMidiToggle.setToggleState(true, juce::dontSendNotification);

    addAndMakeVisible(vocalsToggle);
    addAndMakeVisible(drumsToggle);
    addAndMakeVisible(bassToggle);
    addAndMakeVisible(melodyToggle);
    addAndMakeVisible(otherToggle);
    addAndMakeVisible(exportOptionsLabel);
    addAndMakeVisible(exportWavToggle);
    addAndMakeVisible(exportMidiToggle);

    auto setupSlider = [](juce::Slider& slider)
    {
        slider.setRange(0.0, 1.0, 0.01);
        slider.setValue(1.0);
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    };

    setupSlider(vocalsSlider);
    setupSlider(drumsSlider);
    setupSlider(bassSlider);
    setupSlider(melodySlider);
    setupSlider(otherSlider);

    addAndMakeVisible(vocalsSlider);
    addAndMakeVisible(drumsSlider);
    addAndMakeVisible(bassSlider);
    addAndMakeVisible(melodySlider);
    addAndMakeVisible(otherSlider);

    exportButton.onClick = [this]() { onExportClicked(); };
    exportButton.setEnabled(false);
    addAndMakeVisible(exportButton);

    statusLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(statusLabel);

    progressBar.setPercentageDisplay(true);
    addAndMakeVisible(progressBar);
}

void StemSeparationPanel::applyDarkTheme()
{
    auto textColour = juce::Colour(0xfff8fafc);
    auto dimTextColour = juce::Colour(0xff94a3b8);
    auto primaryColour = juce::Colour(0xff6366f1);

    dropZoneLabel.setColour(juce::Label::textColourId, dimTextColour);
    statusLabel.setColour(juce::Label::textColourId, textColour);

    vocalsToggle.setColour(juce::ToggleButton::textColourId, textColour);
    drumsToggle.setColour(juce::ToggleButton::textColourId, textColour);
    bassToggle.setColour(juce::ToggleButton::textColourId, textColour);
    melodyToggle.setColour(juce::ToggleButton::textColourId, textColour);
    otherToggle.setColour(juce::ToggleButton::textColourId, textColour);

    exportOptionsLabel.setColour(juce::Label::textColourId, textColour);
    exportWavToggle.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff22d3ee));
    exportMidiToggle.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff22d3ee));

    separateButton.setColour(juce::TextButton::buttonColourId, primaryColour);
    exportButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff10b981));
}

void StemSeparationPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f0f1a));

    auto bounds = getLocalBounds().toFloat();
    auto glowGradient = juce::ColourGradient(
        juce::Colour(0xff8b5cf6).withAlpha(0.08f), bounds.getCentreX(), 0.0f,
        juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getHeight() * 0.5f,
        false);

    g.setGradientFill(glowGradient);
    g.fillRect(bounds);

    auto dropZone = getLocalBounds().reduced(20).removeFromTop(100);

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

void StemSeparationPanel::resized()
{
    auto bounds = getLocalBounds().reduced(20);

    auto dropZone = bounds.removeFromTop(100);
    dropZoneLabel.setBounds(dropZone.reduced(10));

    bounds.removeFromTop(10);

    auto buttonRow = bounds.removeFromTop(35);
    int buttonWidth = (buttonRow.getWidth() - 20) / 3;
    browseButton.setBounds(buttonRow.removeFromLeft(buttonWidth));
    buttonRow.removeFromLeft(10);
    recordButton.setBounds(buttonRow.removeFromLeft(buttonWidth));
    buttonRow.removeFromLeft(10);
    separateButton.setBounds(buttonRow);

    bounds.removeFromTop(20);

    auto stemArea = bounds.removeFromTop(200);
    int stemWidth = stemArea.getWidth() / 5;

    auto setupStemColumn = [&](juce::ToggleButton& toggle, juce::Slider& slider, int index)
    {
        auto col = stemArea.removeFromLeft(stemWidth);
        toggle.setBounds(col.removeFromTop(30));
        slider.setBounds(col.reduced(10, 5));
    };

    setupStemColumn(vocalsToggle, vocalsSlider, 0);
    setupStemColumn(drumsToggle, drumsSlider, 1);
    setupStemColumn(bassToggle, bassSlider, 2);
    setupStemColumn(melodyToggle, melodySlider, 3);
    setupStemColumn(otherToggle, otherSlider, 4);

    bounds.removeFromTop(10);

    exportOptionsLabel.setBounds(bounds.removeFromTop(20));
    bounds.removeFromTop(5);

    auto exportRow = bounds.removeFromTop(25);
    exportWavToggle.setBounds(exportRow.removeFromLeft(120));
    exportRow.removeFromLeft(20);
    exportMidiToggle.setBounds(exportRow.removeFromLeft(120));

    bounds.removeFromTop(10);

    exportButton.setBounds(bounds.removeFromTop(35));

    bounds.removeFromTop(10);

    progressBar.setBounds(bounds.removeFromTop(20));
    bounds.removeFromTop(10);
    statusLabel.setBounds(bounds.removeFromTop(30));
}

bool StemSeparationPanel::isInterestedInFileDrag(const juce::StringArray& files)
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

void StemSeparationPanel::filesDropped(const juce::StringArray& files, int x, int y)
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
            separateButton.setEnabled(true);
            break;
        }
    }

    repaint();
}

void StemSeparationPanel::onBrowseClicked()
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
                separateButton.setEnabled(true);
            }
        });
}

void StemSeparationPanel::onRecordClicked()
{
    auto& recordedBuffer = audioProcessor.getRecordedBuffer();
    if (recordedBuffer.getNumSamples() > 0)
    {
        auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("recorded_audio.wav");

        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            format.createWriterFor(new juce::FileOutputStream(tempFile),
                                   44100.0, recordedBuffer.getNumChannels(), 16, {}, 0));

        if (writer != nullptr)
        {
            writer->writeFromAudioSampleBuffer(recordedBuffer, 0, recordedBuffer.getNumSamples());
            writer.reset();

            selectedFile = tempFile;
            dropZoneLabel.setText("Using recorded audio", juce::dontSendNotification);
            separateButton.setEnabled(true);
        }
    }
    else
    {
        statusLabel.setText("No recorded audio available", juce::dontSendNotification);
    }
}

void StemSeparationPanel::onSeparateClicked()
{
    if (!selectedFile.existsAsFile() || isSeparating)
        return;

    isSeparating = true;
    progress = 0.0;
    separateButton.setEnabled(false);
    exportButton.setEnabled(false);
    statusLabel.setText("Uploading and separating...", juce::dontSendNotification);

    audioProcessor.getApiClient().separateStems(selectedFile,
        [this](const StemSeparationResult& result)
        {
            if (result.success)
            {
                currentJobId = result.id;
                statusLabel.setText("Job created: " + result.id, juce::dontSendNotification);
                startTimer(1000);
            }
            else
            {
                isSeparating = false;
                separateButton.setEnabled(true);
                statusLabel.setText("Error: " + result.error, juce::dontSendNotification);
            }
        });
}

void StemSeparationPanel::onExportClicked()
{
    if (currentResult.vocalsUrl.isEmpty() && currentResult.drumsUrl.isEmpty() &&
        currentResult.bassUrl.isEmpty() && currentResult.otherUrl.isEmpty())
    {
        statusLabel.setText("No stems available to export", juce::dontSendNotification);
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Select export folder",
        juce::File{},
        ""
    );

    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto folder = fc.getResult();
            if (folder.isDirectory())
            {
                exportStemsToFolder(folder);
            }
        });
}

void StemSeparationPanel::exportStemsToFolder(const juce::File& folder)
{
    exportFolder = folder;
    pendingDownloads = 0;
    completedDownloads = 0;

    bool exportWav = exportWavToggle.getToggleState();
    bool exportMidi = exportMidiToggle.getToggleState();

    if (!exportWav && !exportMidi)
    {
        statusLabel.setText("Select WAV Audio or MIDI Notes to export", juce::dontSendNotification);
        return;
    }

    struct StemInfo
    {
        juce::String url;
        juce::String filename;
    };

    std::vector<StemInfo> stemsToDownload;

    if (exportWav)
    {
        if (currentResult.vocalsUrl.isNotEmpty() && vocalsToggle.getToggleState())
            stemsToDownload.push_back({currentResult.vocalsUrl, "vocals.wav"});
        if (currentResult.drumsUrl.isNotEmpty() && drumsToggle.getToggleState())
            stemsToDownload.push_back({currentResult.drumsUrl, "drums.wav"});
        if (currentResult.bassUrl.isNotEmpty() && bassToggle.getToggleState())
            stemsToDownload.push_back({currentResult.bassUrl, "bass.wav"});
        if (currentResult.otherUrl.isNotEmpty() && otherToggle.getToggleState())
            stemsToDownload.push_back({currentResult.otherUrl, "other.wav"});
    }

    if (exportMidi)
    {
        if (currentResult.vocalsMidiUrl.isNotEmpty() && vocalsToggle.getToggleState())
            stemsToDownload.push_back({currentResult.vocalsMidiUrl, "vocals.mid"});
        if (currentResult.bassMidiUrl.isNotEmpty() && bassToggle.getToggleState())
            stemsToDownload.push_back({currentResult.bassMidiUrl, "bass.mid"});
        if (currentResult.otherMidiUrl.isNotEmpty() && otherToggle.getToggleState())
            stemsToDownload.push_back({currentResult.otherMidiUrl, "other.mid"});
    }

    pendingDownloads = static_cast<int>(stemsToDownload.size());

    if (pendingDownloads == 0)
    {
        statusLabel.setText("No stems selected for export", juce::dontSendNotification);
        return;
    }

    statusLabel.setText("Downloading " + juce::String(pendingDownloads) + " files...", juce::dontSendNotification);
    exportButton.setEnabled(false);

    for (const auto& stem : stemsToDownload)
    {
        auto destFile = folder.getChildFile(stem.filename);
        audioProcessor.getApiClient().downloadFile(stem.url, destFile,
            [this](bool success)
            {
                completedDownloads++;
                if (completedDownloads >= pendingDownloads)
                {
                    exportButton.setEnabled(true);
                    if (success)
                        statusLabel.setText("Exported to " + exportFolder.getFullPathName(), juce::dontSendNotification);
                    else
                        statusLabel.setText("Some files failed to download", juce::dontSendNotification);
                }
            });
    }
}

void StemSeparationPanel::timerCallback()
{
    pollSeparationStatus();
}

void StemSeparationPanel::pollSeparationStatus()
{
    if (currentJobId.isEmpty())
        return;

    audioProcessor.getApiClient().getStemStatus(currentJobId,
        [this](const StemSeparationResult& result)
        {
            if (result.vocalsUrl.isNotEmpty())
            {
                stopTimer();
                isSeparating = false;
                progress = 1.0;
                currentResult = result;
                separateButton.setEnabled(true);
                exportButton.setEnabled(true);
                statusLabel.setText("Separation complete!", juce::dontSendNotification);
            }
            else if (!result.success)
            {
                stopTimer();
                isSeparating = false;
                progress = 0.0;
                separateButton.setEnabled(true);
                statusLabel.setText("Failed: " + result.error, juce::dontSendNotification);
            }
            else
            {
                progress = juce::jmin(progress + 0.1, 0.9);
                statusLabel.setText("Processing...", juce::dontSendNotification);
            }
        });
}

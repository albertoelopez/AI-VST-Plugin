#include "StemSeparationPanel.h"
#include <vector>

void StemHistoryModel::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= static_cast<int>(items.size()))
        return;

    const auto& item = items[static_cast<size_t>(row)];

    if (selected)
        g.fillAll(juce::Colour(0xff6366f1).withAlpha(0.3f));
    else
        g.fillAll(juce::Colour(0xff1a1a2e));

    g.setColour(juce::Colour(0xff22d3ee));
    g.setFont(juce::Font(10.0f));
    g.drawText(item.getTypeString().toUpperCase(), 5, 2, w - 10, 12, juce::Justification::left);

    g.setColour(juce::Colour(0xfff8fafc));
    g.setFont(juce::Font(11.0f));
    juce::String displayText = item.type == HistoryItemType::Generation
        ? item.prompt.substring(0, 30) + (item.prompt.length() > 30 ? "..." : "")
        : item.sourceFileName;
    g.drawText(displayText, 5, 14, w - 10, 14, juce::Justification::left);

    g.setColour(juce::Colour(0xff64748b));
    g.setFont(juce::Font(9.0f));
    g.drawText(item.timestamp.formatted("%m/%d %H:%M"), 5, h - 14, w - 10, 12, juce::Justification::left);
}

StemSeparationPanel::StemSeparationPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    setupUI();
    applyDarkTheme();
    refreshHistoryList();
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

    historyToggle.onClick = [this]() {
        historyExpanded = !historyExpanded;
        historyToggle.setButtonText(historyExpanded ? "▼ Audio History" : "▶ Audio History");
        if (historyExpanded)
            refreshHistoryList();
        historyList.setVisible(historyExpanded);
        useHistoryButton.setVisible(historyExpanded);
        resized();
    };
    addAndMakeVisible(historyToggle);

    historyList.setModel(&historyModel);
    historyList.setRowHeight(42);
    historyList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff1a1a2e));
    historyList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff2a2a4a));
    historyList.setVisible(false);
    addAndMakeVisible(historyList);

    useHistoryButton.onClick = [this]() { onUseHistoryClicked(); };
    useHistoryButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff8b5cf6));
    useHistoryButton.setVisible(false);
    addAndMakeVisible(useHistoryButton);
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

    historyToggle.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    historyToggle.setColour(juce::TextButton::textColourOffId, textColour);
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
    auto bounds = getLocalBounds().reduced(15);

    auto dropZone = bounds.removeFromTop(60);
    dropZoneLabel.setBounds(dropZone.reduced(8));

    bounds.removeFromTop(8);

    auto buttonRow = bounds.removeFromTop(30);
    int buttonWidth = (buttonRow.getWidth() - 10) / 2;
    browseButton.setBounds(buttonRow.removeFromLeft(buttonWidth));
    buttonRow.removeFromLeft(10);
    separateButton.setBounds(buttonRow);

    bounds.removeFromTop(10);

    auto stemArea = bounds.removeFromTop(100);
    int stemWidth = stemArea.getWidth() / 5;

    auto setupStemColumn = [&](juce::ToggleButton& toggle, juce::Slider& slider, int index)
    {
        juce::ignoreUnused(index);
        auto col = stemArea.removeFromLeft(stemWidth);
        toggle.setBounds(col.removeFromTop(22));
        slider.setBounds(col.reduced(8, 2));
    };

    setupStemColumn(vocalsToggle, vocalsSlider, 0);
    setupStemColumn(drumsToggle, drumsSlider, 1);
    setupStemColumn(bassToggle, bassSlider, 2);
    setupStemColumn(melodyToggle, melodySlider, 3);
    setupStemColumn(otherToggle, otherSlider, 4);

    bounds.removeFromTop(6);

    exportOptionsLabel.setBounds(bounds.removeFromTop(18));
    bounds.removeFromTop(3);

    auto exportRow = bounds.removeFromTop(22);
    exportWavToggle.setBounds(exportRow.removeFromLeft(100));
    exportRow.removeFromLeft(15);
    exportMidiToggle.setBounds(exportRow.removeFromLeft(100));

    bounds.removeFromTop(8);

    exportButton.setBounds(bounds.removeFromTop(28));

    bounds.removeFromTop(6);

    progressBar.setBounds(bounds.removeFromTop(16));
    bounds.removeFromTop(4);
    statusLabel.setBounds(bounds.removeFromTop(22));

    bounds.removeFromTop(8);

    historyToggle.setBounds(bounds.removeFromTop(28));

    if (historyExpanded)
    {
        bounds.removeFromTop(5);

        auto historyButtonRow = bounds.removeFromBottom(30);
        useHistoryButton.setBounds(historyButtonRow);

        bounds.removeFromBottom(5);
        historyList.setBounds(bounds);
    }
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
                saveToHistory();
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

void StemSeparationPanel::saveToHistory()
{
    HistoryItem item;
    item.id = juce::Uuid().toString();
    item.type = HistoryItemType::StemSeparation;
    item.timestamp = juce::Time::getCurrentTime();
    item.sourceFileName = selectedFile.getFileName();
    item.vocalsUrl = currentResult.vocalsUrl;
    item.drumsUrl = currentResult.drumsUrl;
    item.bassUrl = currentResult.bassUrl;
    item.otherUrl = currentResult.otherUrl;
    item.vocalsMidiUrl = currentResult.vocalsMidiUrl;
    item.bassMidiUrl = currentResult.bassMidiUrl;
    item.otherMidiUrl = currentResult.otherMidiUrl;

    audioProcessor.getHistoryManager().addItem(item);
    refreshHistoryList();
}

void StemSeparationPanel::loadFromHistory(const HistoryItem& item)
{
    if (item.type != HistoryItemType::StemSeparation)
        return;

    currentResult.vocalsUrl = item.vocalsUrl;
    currentResult.drumsUrl = item.drumsUrl;
    currentResult.bassUrl = item.bassUrl;
    currentResult.otherUrl = item.otherUrl;
    currentResult.vocalsMidiUrl = item.vocalsMidiUrl;
    currentResult.bassMidiUrl = item.bassMidiUrl;
    currentResult.otherMidiUrl = item.otherMidiUrl;

    dropZoneLabel.setText("Loaded: " + item.sourceFileName, juce::dontSendNotification);
    exportButton.setEnabled(true);
    statusLabel.setText("Stems loaded from history", juce::dontSendNotification);
}

void StemSeparationPanel::refreshHistoryList()
{
    auto allItems = audioProcessor.getHistoryManager().getAllItems();
    std::vector<HistoryItem> audioItems;

    for (const auto& item : allItems)
    {
        if (item.type == HistoryItemType::Generation && item.outputUrl.isNotEmpty())
            audioItems.push_back(item);
        else if (item.type == HistoryItemType::StemSeparation)
            audioItems.push_back(item);
    }

    historyModel.setItems(audioItems);
    historyList.updateContent();
    historyList.repaint();
}

void StemSeparationPanel::onUseHistoryClicked()
{
    int selectedRow = historyList.getSelectedRow();
    const auto* item = historyModel.getItem(selectedRow);
    if (item == nullptr)
        return;

    if (item->type == HistoryItemType::Generation && item->outputUrl.isNotEmpty())
    {
        auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("history_audio_" + item->id + ".wav");

        statusLabel.setText("Downloading audio from history...", juce::dontSendNotification);

        audioProcessor.getApiClient().downloadFile(item->outputUrl, tempFile,
            [this, tempFile](bool success)
            {
                if (success && tempFile.existsAsFile())
                {
                    selectedFile = tempFile;
                    dropZoneLabel.setText("Selected: " + tempFile.getFileName(), juce::dontSendNotification);
                    separateButton.setEnabled(true);
                    statusLabel.setText("Audio loaded - ready to separate", juce::dontSendNotification);
                }
                else
                {
                    statusLabel.setText("Failed to download audio", juce::dontSendNotification);
                }
            });
    }
    else if (item->type == HistoryItemType::StemSeparation)
    {
        loadFromHistory(*item);
    }
}

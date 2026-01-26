#include "MixAnalysisPanel.h"

void MixHistoryModel::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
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

MixAnalysisPanel::MixAnalysisPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    setupUI();
    applyDarkTheme();
    refreshHistoryList();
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

    historyToggle.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    historyToggle.setColour(juce::TextButton::textColourOffId, textColour);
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
    auto bounds = getLocalBounds().reduced(15);

    auto dropZone = bounds.removeFromTop(55);
    dropZoneLabel.setBounds(dropZone.reduced(8));

    bounds.removeFromTop(6);

    auto buttonRow = bounds.removeFromTop(28);
    browseButton.setBounds(buttonRow.removeFromLeft(buttonRow.getWidth() / 2 - 5));
    buttonRow.removeFromLeft(10);
    analyzeButton.setBounds(buttonRow);

    bounds.removeFromTop(10);

    auto metersArea = bounds.removeFromTop(90);

    auto loudnessRow = metersArea.removeFromTop(26);
    loudnessLabel.setBounds(loudnessRow.removeFromLeft(100));
    loudnessValue.setBounds(loudnessRow.removeFromRight(80));
    loudnessMeter.setBounds(loudnessRow.reduced(4, 3));

    metersArea.removeFromTop(4);

    auto drRow = metersArea.removeFromTop(26);
    dynamicRangeLabel.setBounds(drRow.removeFromLeft(100));
    dynamicRangeValue.setBounds(drRow.removeFromRight(80));
    dynamicRangeMeter.setBounds(drRow.reduced(4, 3));

    metersArea.removeFromTop(4);

    auto swRow = metersArea.removeFromTop(26);
    stereoWidthLabel.setBounds(swRow.removeFromLeft(100));
    stereoWidthValue.setBounds(swRow.removeFromRight(80));
    stereoWidthMeter.setBounds(swRow.reduced(4, 3));

    bounds.removeFromTop(8);

    enhancementsLabel.setBounds(bounds.removeFromTop(20));
    bounds.removeFromTop(3);

    auto toggleRow = bounds.removeFromTop(22);
    int toggleWidth = toggleRow.getWidth() / 3;
    eqToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
    compressionToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
    stereoToggle.setBounds(toggleRow);

    bounds.removeFromTop(8);

    auto actionRow = bounds.removeFromTop(28);
    applyButton.setBounds(actionRow.removeFromLeft(actionRow.getWidth() / 2 - 5));
    actionRow.removeFromLeft(10);
    downloadButton.setBounds(actionRow);

    bounds.removeFromTop(6);

    progressBar.setBounds(bounds.removeFromTop(14));
    bounds.removeFromTop(4);
    statusLabel.setBounds(bounds.removeFromTop(20));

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
                saveToHistory();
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

void MixAnalysisPanel::saveToHistory()
{
    HistoryItem item;
    item.id = juce::Uuid().toString();
    item.type = HistoryItemType::MixAnalysis;
    item.timestamp = juce::Time::getCurrentTime();
    item.sourceFileName = selectedFile.getFileName();
    item.loudness = currentResult.loudness;
    item.dynamicRange = currentResult.dynamicRange;
    item.stereoWidth = currentResult.stereoWidth;
    item.mixOutputUrl = processedAudioUrl;

    audioProcessor.getHistoryManager().addItem(item);
    refreshHistoryList();
}

void MixAnalysisPanel::refreshHistoryList()
{
    std::vector<HistoryItem> audioItems;
    auto& historyManager = audioProcessor.getHistoryManager();

    for (const auto& item : historyManager.getItemsByType(HistoryItemType::Generation))
    {
        if (item.outputUrl.isNotEmpty())
            audioItems.push_back(item);
    }

    for (const auto& item : historyManager.getItemsByType(HistoryItemType::StemSeparation))
    {
        audioItems.push_back(item);
    }

    std::sort(audioItems.begin(), audioItems.end(),
        [](const HistoryItem& a, const HistoryItem& b) {
            return a.timestamp > b.timestamp;
        });

    historyModel.setItems(audioItems);
    historyList.updateContent();
    historyList.repaint();
}

void MixAnalysisPanel::onUseHistoryClicked()
{
    int selectedRow = historyList.getSelectedRow();
    const auto* item = historyModel.getItem(selectedRow);
    if (item == nullptr)
        return;

    if (item->type == HistoryItemType::Generation && item->outputUrl.isNotEmpty())
    {
        statusLabel.setText("Loading audio from history...", juce::dontSendNotification);

        auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getChildFile("mix_" + juce::Uuid().toString() + ".wav");

        juce::URL audioUrl(item->outputUrl);
        auto inputStream = audioUrl.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress));

        if (inputStream != nullptr)
        {
            juce::FileOutputStream outputStream(tempFile);
            if (outputStream.openedOk())
            {
                outputStream.writeFromInputStream(*inputStream, -1);
                outputStream.flush();

                selectedFile = tempFile;
                dropZoneLabel.setText("From history: " + item->prompt.substring(0, 25) + "...", juce::dontSendNotification);
                analyzeButton.setEnabled(true);
                statusLabel.setText("Ready to analyze", juce::dontSendNotification);
            }
            else
            {
                statusLabel.setText("Error: Could not save temp file", juce::dontSendNotification);
            }
        }
        else
        {
            statusLabel.setText("Error: Could not fetch audio", juce::dontSendNotification);
        }
    }
    else if (item->type == HistoryItemType::StemSeparation)
    {
        juce::StringArray stemUrls;
        juce::StringArray stemNames;

        if (item->vocalsUrl.isNotEmpty()) { stemUrls.add(item->vocalsUrl); stemNames.add("Vocals"); }
        if (item->drumsUrl.isNotEmpty()) { stemUrls.add(item->drumsUrl); stemNames.add("Drums"); }
        if (item->bassUrl.isNotEmpty()) { stemUrls.add(item->bassUrl); stemNames.add("Bass"); }
        if (item->otherUrl.isNotEmpty()) { stemUrls.add(item->otherUrl); stemNames.add("Other"); }

        if (stemUrls.isEmpty())
        {
            statusLabel.setText("No stems available in this item", juce::dontSendNotification);
            return;
        }

        auto menu = juce::PopupMenu();
        for (int i = 0; i < stemUrls.size(); ++i)
        {
            menu.addItem(i + 1, stemNames[i]);
        }

        auto stemUrlsCopy = stemUrls;
        auto stemNamesCopy = stemNames;
        menu.showMenuAsync(juce::PopupMenu::Options(),
            [this, stemUrlsCopy, stemNamesCopy](int result)
            {
                if (result > 0 && result <= stemUrlsCopy.size())
                {
                    auto stemUrl = stemUrlsCopy[result - 1];
                    auto stemName = stemNamesCopy[result - 1];

                    statusLabel.setText("Loading " + stemName + " stem...", juce::dontSendNotification);

                    auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                        .getChildFile("mix_stem_" + juce::Uuid().toString() + ".wav");

                    juce::URL audioUrl(stemUrl);
                    auto inputStream = audioUrl.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress));

                    if (inputStream != nullptr)
                    {
                        juce::FileOutputStream outputStream(tempFile);
                        if (outputStream.openedOk())
                        {
                            outputStream.writeFromInputStream(*inputStream, -1);
                            outputStream.flush();

                            selectedFile = tempFile;
                            dropZoneLabel.setText("Stem: " + stemName, juce::dontSendNotification);
                            analyzeButton.setEnabled(true);
                            statusLabel.setText("Ready to analyze " + stemName + " stem", juce::dontSendNotification);
                        }
                        else
                        {
                            statusLabel.setText("Error: Could not save temp file", juce::dontSendNotification);
                        }
                    }
                    else
                    {
                        statusLabel.setText("Error: Could not fetch stem", juce::dontSendNotification);
                    }
                }
            });
    }
}

void MixAnalysisPanel::loadFromHistory(const HistoryItem& item)
{
    if (item.type != HistoryItemType::MixAnalysis)
        return;

    currentResult.loudness = item.loudness;
    currentResult.dynamicRange = item.dynamicRange;
    currentResult.stereoWidth = item.stereoWidth;
    processedAudioUrl = item.mixOutputUrl;

    updateMeters(currentResult);

    dropZoneLabel.setText("Loaded: " + item.sourceFileName, juce::dontSendNotification);
    applyButton.setEnabled(true);

    if (processedAudioUrl.isNotEmpty())
    {
        downloadButton.setEnabled(true);
    }

    statusLabel.setText("Mix loaded from history", juce::dontSendNotification);
}

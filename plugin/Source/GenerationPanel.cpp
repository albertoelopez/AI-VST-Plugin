#include "GenerationPanel.h"

void GenerationHistoryModel::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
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
    g.drawText(item.generationType.toUpperCase(), 5, 2, w - 10, 12, juce::Justification::left);

    g.setColour(juce::Colour(0xfff8fafc));
    g.setFont(juce::Font(11.0f));
    auto displayText = item.prompt.substring(0, 40) + (item.prompt.length() > 40 ? "..." : "");
    g.drawText(displayText, 5, 14, w - 10, 14, juce::Justification::left);

    g.setColour(juce::Colour(0xff64748b));
    g.setFont(juce::Font(9.0f));
    g.drawText(item.timestamp.formatted("%m/%d %H:%M"), 5, h - 14, w - 10, 12, juce::Justification::left);
}

GenerationPanel::GenerationPanel(AIVSTAudioProcessor& processor)
    : audioProcessor(processor)
{
    setupUI();
    applyDarkTheme();
    refreshHistoryList();
}

GenerationPanel::~GenerationPanel()
{
    stopTimer();
}

void GenerationPanel::setupUI()
{
    addAndMakeVisible(promptLabel);
    promptEditor.setMultiLine(false);
    promptEditor.setTextToShowWhenEmpty("Enter a prompt like 'upbeat synth melody in C major'...", juce::Colours::grey);
    addAndMakeVisible(promptEditor);

    addAndMakeVisible(typeLabel);
    typeSelector.addItem("Melody", 1);
    typeSelector.addItem("Chords", 2);
    typeSelector.addItem("Bass", 3);
    typeSelector.addItem("Drums", 4);
    typeSelector.setSelectedId(1);
    addAndMakeVisible(typeSelector);

    addAndMakeVisible(keyLabel);
    keySelector.addItem("C Major", 1);
    keySelector.addItem("C Minor", 2);
    keySelector.addItem("D Major", 3);
    keySelector.addItem("D Minor", 4);
    keySelector.addItem("E Major", 5);
    keySelector.addItem("E Minor", 6);
    keySelector.addItem("F Major", 7);
    keySelector.addItem("F Minor", 8);
    keySelector.addItem("G Major", 9);
    keySelector.addItem("G Minor", 10);
    keySelector.addItem("A Major", 11);
    keySelector.addItem("A Minor", 12);
    keySelector.addItem("B Major", 13);
    keySelector.addItem("B Minor", 14);
    keySelector.setSelectedId(1);
    addAndMakeVisible(keySelector);

    addAndMakeVisible(tempoLabel);
    tempoSlider.setRange(60, 200, 1);
    tempoSlider.setValue(120);
    tempoSlider.setTextValueSuffix(" BPM");
    tempoSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 80, 20);
    addAndMakeVisible(tempoSlider);

    generateButton.onClick = [this]() { onGenerateClicked(); };
    addAndMakeVisible(generateButton);

    downloadButton.onClick = [this]() { onDownloadClicked(); };
    downloadButton.setEnabled(false);
    addAndMakeVisible(downloadButton);

    statusLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(statusLabel);

    progressBar.setPercentageDisplay(true);
    addAndMakeVisible(progressBar);

    historyToggle.onClick = [this]() {
        historyExpanded = !historyExpanded;
        historyToggle.setButtonText(historyExpanded ? "▼ History" : "▶ History");
        historyList.setVisible(historyExpanded);
        loadHistoryButton.setVisible(historyExpanded);
        deleteHistoryButton.setVisible(historyExpanded);
        resized();
    };
    addAndMakeVisible(historyToggle);

    historyList.setModel(&historyModel);
    historyList.setRowHeight(42);
    historyList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff1a1a2e));
    historyList.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff2a2a4a));
    historyList.setVisible(false);
    addAndMakeVisible(historyList);

    loadHistoryButton.onClick = [this]() { onLoadHistoryClicked(); };
    loadHistoryButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff6366f1));
    loadHistoryButton.setVisible(false);
    addAndMakeVisible(loadHistoryButton);

    deleteHistoryButton.onClick = [this]() { onDeleteHistoryClicked(); };
    deleteHistoryButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffef4444));
    deleteHistoryButton.setVisible(false);
    addAndMakeVisible(deleteHistoryButton);
}

void GenerationPanel::applyDarkTheme()
{
    auto surfaceColour = juce::Colour(0xff1a1a2e);
    auto textColour = juce::Colour(0xfff8fafc);
    auto dimTextColour = juce::Colour(0xff94a3b8);
    auto primaryColour = juce::Colour(0xff6366f1);
    auto accentColour = juce::Colour(0xff22d3ee);

    promptLabel.setColour(juce::Label::textColourId, textColour);
    typeLabel.setColour(juce::Label::textColourId, dimTextColour);
    keyLabel.setColour(juce::Label::textColourId, dimTextColour);
    tempoLabel.setColour(juce::Label::textColourId, dimTextColour);
    statusLabel.setColour(juce::Label::textColourId, textColour);

    promptEditor.setColour(juce::TextEditor::backgroundColourId, surfaceColour);
    promptEditor.setColour(juce::TextEditor::textColourId, textColour);
    promptEditor.setColour(juce::TextEditor::outlineColourId, surfaceColour.brighter(0.2f));
    promptEditor.setColour(juce::TextEditor::focusedOutlineColourId, accentColour);

    generateButton.setColour(juce::TextButton::buttonColourId, primaryColour);
    downloadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff10b981));

    historyToggle.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    historyToggle.setColour(juce::TextButton::textColourOffId, textColour);
}

void GenerationPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f0f1a));

    auto bounds = getLocalBounds().toFloat();
    auto glowGradient = juce::ColourGradient(
        juce::Colour(0xff6366f1).withAlpha(0.08f), bounds.getCentreX(), 0.0f,
        juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getHeight() * 0.5f,
        false);

    g.setGradientFill(glowGradient);
    g.fillRect(bounds);
}

void GenerationPanel::resized()
{
    auto bounds = getLocalBounds().reduced(15);

    auto promptRow = bounds.removeFromTop(50);
    promptLabel.setBounds(promptRow.removeFromTop(18));
    promptEditor.setBounds(promptRow);

    bounds.removeFromTop(8);

    auto controlsRow = bounds.removeFromTop(28);
    int controlWidth = (controlsRow.getWidth() - 20) / 4;

    typeLabel.setBounds(controlsRow.removeFromLeft(35));
    typeSelector.setBounds(controlsRow.removeFromLeft(controlWidth - 35));
    controlsRow.removeFromLeft(8);

    keyLabel.setBounds(controlsRow.removeFromLeft(25));
    keySelector.setBounds(controlsRow.removeFromLeft(controlWidth - 25));
    controlsRow.removeFromLeft(8);

    tempoLabel.setBounds(controlsRow.removeFromLeft(45));
    tempoSlider.setBounds(controlsRow);

    bounds.removeFromTop(12);

    auto buttonRow = bounds.removeFromTop(35);
    int buttonWidth = (buttonRow.getWidth() - 10) / 2;

    generateButton.setBounds(buttonRow.removeFromLeft(buttonWidth));
    buttonRow.removeFromLeft(10);
    downloadButton.setBounds(buttonRow);

    bounds.removeFromTop(12);

    progressBar.setBounds(bounds.removeFromTop(18));
    bounds.removeFromTop(8);
    statusLabel.setBounds(bounds.removeFromTop(25));

    bounds.removeFromTop(10);

    historyToggle.setBounds(bounds.removeFromTop(28));

    if (historyExpanded)
    {
        bounds.removeFromTop(5);

        auto historyButtonRow = bounds.removeFromBottom(30);
        loadHistoryButton.setBounds(historyButtonRow.removeFromLeft(historyButtonRow.getWidth() / 2 - 5));
        historyButtonRow.removeFromLeft(10);
        deleteHistoryButton.setBounds(historyButtonRow);

        bounds.removeFromBottom(5);
        historyList.setBounds(bounds);
    }
}

void GenerationPanel::onGenerateClicked()
{
    if (isGenerating)
        return;

    juce::String prompt = promptEditor.getText();
    if (prompt.isEmpty())
    {
        statusLabel.setText("Please enter a prompt", juce::dontSendNotification);
        return;
    }

    isGenerating = true;
    progress = 0.0;
    generateButton.setEnabled(false);
    statusLabel.setText("Generating...", juce::dontSendNotification);

    juce::String type = typeSelector.getText().toLowerCase();
    juce::String key = keySelector.getText();
    int tempo = static_cast<int>(tempoSlider.getValue());

    lastPrompt = prompt;
    lastType = type;
    lastKey = key;
    lastTempo = tempo;

    audioProcessor.getApiClient().generateMelody(prompt, type, key, tempo,
        [this](const GenerationResult& result)
        {
            if (result.success)
            {
                currentJobId = result.id;
                statusLabel.setText("Job created: " + result.id, juce::dontSendNotification);
                startTimer(1000);
            }
            else
            {
                isGenerating = false;
                generateButton.setEnabled(true);
                statusLabel.setText("Error: " + result.error, juce::dontSendNotification);
            }
        });
}

void GenerationPanel::timerCallback()
{
    pollGenerationStatus();
}

void GenerationPanel::pollGenerationStatus()
{
    if (currentJobId.isEmpty())
        return;

    audioProcessor.getApiClient().getGenerationStatus(currentJobId,
        [this](const GenerationResult& result)
        {
            if (result.status == "completed")
            {
                stopTimer();
                isGenerating = false;
                progress = 1.0;
                generateButton.setEnabled(true);

                if (result.outputUrl.isNotEmpty())
                {
                    lastOutputUrl = result.outputUrl;
                    downloadButton.setEnabled(true);
                    statusLabel.setText("Complete! Loading audio...", juce::dontSendNotification);
                    audioProcessor.loadGeneratedAudio(juce::URL(result.outputUrl));
                    saveToHistory(result.outputUrl);
                }
                else
                {
                    statusLabel.setText("Complete (no audio URL)", juce::dontSendNotification);
                }
            }
            else if (result.status == "failed")
            {
                stopTimer();
                isGenerating = false;
                progress = 0.0;
                generateButton.setEnabled(true);
                statusLabel.setText("Failed: " + result.error, juce::dontSendNotification);
            }
            else
            {
                progress = juce::jmin(progress + 0.1, 0.9);
                statusLabel.setText("Processing: " + result.status, juce::dontSendNotification);
            }
        });
}

void GenerationPanel::onDownloadClicked()
{
    if (lastOutputUrl.isEmpty())
    {
        statusLabel.setText("No audio to download", juce::dontSendNotification);
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Save Generated Audio",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("ai_generated.wav"),
        "*.wav");

    auto urlToDownload = lastOutputUrl;

    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser, urlToDownload](const juce::FileChooser& fc)
        {
            auto results = fc.getResults();
            if (results.isEmpty())
                return;

            juce::File outputFile = results[0];
            statusLabel.setText("Downloading...", juce::dontSendNotification);

            juce::URL audioUrl(urlToDownload);
            auto inputStream = audioUrl.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress));

            if (inputStream != nullptr)
            {
                juce::FileOutputStream outputStream(outputFile);
                if (outputStream.openedOk())
                {
                    outputStream.writeFromInputStream(*inputStream, -1);
                    statusLabel.setText("Saved to: " + outputFile.getFileName(), juce::dontSendNotification);
                }
                else
                {
                    statusLabel.setText("Error: Could not write file", juce::dontSendNotification);
                }
            }
            else
            {
                statusLabel.setText("Error: Could not download audio", juce::dontSendNotification);
            }
        });
}

void GenerationPanel::saveToHistory(const juce::String& outputUrl)
{
    HistoryItem item;
    item.id = juce::Uuid().toString();
    item.type = HistoryItemType::Generation;
    item.timestamp = juce::Time::getCurrentTime();
    item.prompt = lastPrompt;
    item.generationType = lastType;
    item.key = lastKey;
    item.tempo = lastTempo;
    item.outputUrl = outputUrl;

    audioProcessor.getHistoryManager().addItem(item);
    refreshHistoryList();
}

void GenerationPanel::refreshHistoryList()
{
    auto items = audioProcessor.getHistoryManager().getItemsByType(HistoryItemType::Generation);
    historyModel.setItems(items);
    historyList.updateContent();
    historyList.repaint();
}

void GenerationPanel::onLoadHistoryClicked()
{
    int selectedRow = historyList.getSelectedRow();
    const auto* item = historyModel.getItem(selectedRow);
    if (item != nullptr)
    {
        loadFromHistory(*item);
    }
}

void GenerationPanel::onDeleteHistoryClicked()
{
    int selectedRow = historyList.getSelectedRow();
    const auto* item = historyModel.getItem(selectedRow);
    if (item != nullptr)
    {
        audioProcessor.getHistoryManager().removeItem(item->id);
        refreshHistoryList();
    }
}

void GenerationPanel::loadFromHistory(const HistoryItem& item)
{
    if (item.type != HistoryItemType::Generation)
        return;

    promptEditor.setText(item.prompt);

    for (int i = 0; i < typeSelector.getNumItems(); ++i)
    {
        if (typeSelector.getItemText(i).toLowerCase() == item.generationType.toLowerCase())
        {
            typeSelector.setSelectedItemIndex(i);
            break;
        }
    }

    for (int i = 0; i < keySelector.getNumItems(); ++i)
    {
        if (keySelector.getItemText(i) == item.key)
        {
            keySelector.setSelectedItemIndex(i);
            break;
        }
    }

    tempoSlider.setValue(item.tempo);

    if (item.outputUrl.isNotEmpty())
    {
        lastOutputUrl = item.outputUrl;
        downloadButton.setEnabled(true);
        audioProcessor.loadGeneratedAudio(juce::URL(item.outputUrl));
        statusLabel.setText("Loaded from history", juce::dontSendNotification);
    }
}

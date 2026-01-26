#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "HistoryManager.h"

class GenerationHistoryModel : public juce::ListBoxModel
{
public:
    void setItems(const std::vector<HistoryItem>& newItems) { items = newItems; }
    int getNumRows() override { return static_cast<int>(items.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
    const HistoryItem* getItem(int row) const { return row >= 0 && row < static_cast<int>(items.size()) ? &items[static_cast<size_t>(row)] : nullptr; }
private:
    std::vector<HistoryItem> items;
};

class GenerationPanel : public juce::Component,
                        private juce::Timer
{
public:
    explicit GenerationPanel(AIVSTAudioProcessor& processor);
    ~GenerationPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void loadFromHistory(const HistoryItem& item);

private:
    AIVSTAudioProcessor& audioProcessor;

    juce::Label promptLabel{"promptLabel", "Prompt:"};
    juce::TextEditor promptEditor;

    juce::Label typeLabel{"typeLabel", "Type:"};
    juce::ComboBox typeSelector;

    juce::Label keyLabel{"keyLabel", "Key:"};
    juce::ComboBox keySelector;

    juce::Label tempoLabel{"tempoLabel", "Tempo:"};
    juce::Slider tempoSlider;

    juce::TextButton generateButton{"Generate"};
    juce::TextButton downloadButton{"Download"};

    juce::Label statusLabel;
    juce::ProgressBar progressBar{progress};
    double progress = 0.0;

    juce::TextButton historyToggle{"▶ History"};
    juce::ListBox historyList;
    GenerationHistoryModel historyModel;
    juce::TextButton loadHistoryButton{"Load"};
    juce::TextButton deleteHistoryButton{"Delete"};
    bool historyExpanded = false;

    juce::String currentJobId;
    juce::String lastOutputUrl;
    bool isGenerating = false;

    juce::String lastPrompt;
    juce::String lastType;
    juce::String lastKey;
    int lastTempo = 120;

    void onGenerateClicked();
    void onDownloadClicked();
    void pollGenerationStatus();
    void saveToHistory(const juce::String& outputUrl);
    void refreshHistoryList();
    void onLoadHistoryClicked();
    void onDeleteHistoryClicked();

    void timerCallback() override;

    void setupUI();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenerationPanel)
};

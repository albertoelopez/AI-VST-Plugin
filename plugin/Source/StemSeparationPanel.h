#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "HistoryManager.h"

class StemHistoryModel : public juce::ListBoxModel
{
public:
    void setItems(const std::vector<HistoryItem>& newItems) { items = newItems; }
    int getNumRows() override { return static_cast<int>(items.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
    const HistoryItem* getItem(int row) const { return row >= 0 && row < static_cast<int>(items.size()) ? &items[static_cast<size_t>(row)] : nullptr; }
private:
    std::vector<HistoryItem> items;
};

class StemSeparationPanel : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            private juce::Timer
{
public:
    explicit StemSeparationPanel(AIVSTAudioProcessor& processor);
    ~StemSeparationPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void loadFromHistory(const HistoryItem& item);

private:
    AIVSTAudioProcessor& audioProcessor;

    juce::Label dropZoneLabel{"dropZone", "Drop audio or select from history"};
    juce::TextButton browseButton{"Browse..."};
    juce::TextButton separateButton{"Separate"};

    juce::ToggleButton vocalsToggle{"Vocals"};
    juce::ToggleButton drumsToggle{"Drums"};
    juce::ToggleButton bassToggle{"Bass"};
    juce::ToggleButton melodyToggle{"Melody"};
    juce::ToggleButton otherToggle{"Other"};

    juce::Label exportOptionsLabel{"exportOptions", "Export Options:"};
    juce::ToggleButton exportWavToggle{"WAV Audio"};
    juce::ToggleButton exportMidiToggle{"MIDI Notes"};

    juce::Slider vocalsSlider;
    juce::Slider drumsSlider;
    juce::Slider bassSlider;
    juce::Slider melodySlider;
    juce::Slider otherSlider;

    juce::TextButton exportButton{"Export Stems"};
    juce::Label statusLabel;
    juce::ProgressBar progressBar{progress};
    double progress = 0.0;

    juce::File selectedFile;
    juce::String currentJobId;
    bool isSeparating = false;
    bool isDragging = false;

    StemSeparationResult currentResult;
    juce::File exportFolder;
    int pendingDownloads = 0;
    int completedDownloads = 0;

    juce::TextButton historyToggle{"▶ Audio History"};
    juce::ListBox historyList;
    StemHistoryModel historyModel;
    juce::TextButton useHistoryButton{"Use Selected"};
    bool historyExpanded = false;

    void onBrowseClicked();
    void onSeparateClicked();
    void onExportClicked();
    void pollSeparationStatus();
    void exportStemsToFolder(const juce::File& folder);
    void saveToHistory();
    void refreshHistoryList();
    void onUseHistoryClicked();

    void timerCallback() override;

    void setupUI();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSeparationPanel)
};

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "HistoryManager.h"

class MixHistoryModel : public juce::ListBoxModel
{
public:
    void setItems(const std::vector<HistoryItem>& newItems) { items = newItems; }
    int getNumRows() override { return static_cast<int>(items.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
    const HistoryItem* getItem(int row) const { return row >= 0 && row < static_cast<int>(items.size()) ? &items[static_cast<size_t>(row)] : nullptr; }
private:
    std::vector<HistoryItem> items;
};

class MixAnalysisPanel : public juce::Component,
                         public juce::FileDragAndDropTarget,
                         private juce::Timer
{
public:
    explicit MixAnalysisPanel(AIVSTAudioProcessor& processor);
    ~MixAnalysisPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void loadFromHistory(const HistoryItem& item);

private:
    AIVSTAudioProcessor& audioProcessor;

    juce::Label dropZoneLabel{"dropZone", "Drop audio or select from history"};
    juce::TextButton browseButton{"Browse..."};
    juce::TextButton analyzeButton{"Analyze"};

    juce::Label loudnessLabel{"loudness", "Loudness:"};
    juce::Label loudnessValue;
    juce::Slider loudnessMeter;

    juce::Label dynamicRangeLabel{"dr", "Dynamic Range:"};
    juce::Label dynamicRangeValue;
    juce::Slider dynamicRangeMeter;

    juce::Label stereoWidthLabel{"sw", "Stereo Width:"};
    juce::Label stereoWidthValue;
    juce::Slider stereoWidthMeter;

    juce::Label enhancementsLabel{"enhancements", "AI Enhancements:"};
    juce::ToggleButton eqToggle{"EQ Optimization"};
    juce::ToggleButton compressionToggle{"Dynamic Compression"};
    juce::ToggleButton stereoToggle{"Stereo Enhancement"};

    juce::TextButton applyButton{"Apply Enhancements"};
    juce::TextButton downloadButton{"Download Processed"};
    juce::ProgressBar progressBar{progress};

    juce::Label statusLabel;

    juce::File selectedFile;
    juce::String processedAudioUrl;
    juce::String currentJobId;
    double progress = 0.0;
    bool isDragging = false;
    bool isAnalyzing = false;
    bool isProcessing = false;

    MixAnalysisResult currentResult;

    juce::TextButton historyToggle{"▶ Audio History"};
    juce::ListBox historyList;
    MixHistoryModel historyModel;
    juce::TextButton useHistoryButton{"Use Selected"};
    bool historyExpanded = false;

    void onBrowseClicked();
    void onAnalyzeClicked();
    void onApplyClicked();
    void onDownloadClicked();
    void updateMeters(const MixAnalysisResult& result);
    void timerCallback() override;
    void pollProcessingStatus();
    void saveToHistory();
    void refreshHistoryList();
    void onUseHistoryClicked();

    void setupUI();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixAnalysisPanel)
};

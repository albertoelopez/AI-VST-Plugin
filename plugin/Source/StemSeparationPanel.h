#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"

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

private:
    AIVSTAudioProcessor& audioProcessor;

    juce::Label dropZoneLabel{"dropZone", "Drop audio file here or click to browse"};
    juce::TextButton browseButton{"Browse..."};
    juce::TextButton recordButton{"Use Recorded Audio"};
    juce::TextButton separateButton{"Separate Stems"};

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

    void onBrowseClicked();
    void onRecordClicked();
    void onSeparateClicked();
    void onExportClicked();
    void pollSeparationStatus();
    void exportStemsToFolder(const juce::File& folder);

    void timerCallback() override;

    void setupUI();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSeparationPanel)
};

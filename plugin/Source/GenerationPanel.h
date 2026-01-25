#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class GenerationPanel : public juce::Component,
                        private juce::Timer
{
public:
    explicit GenerationPanel(AIVSTAudioProcessor& processor);
    ~GenerationPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;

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
    juce::TextButton recordButton{"Record Input"};
    juce::TextButton stopButton{"Stop"};
    juce::TextButton downloadButton{"Download"};

    juce::Label statusLabel;
    juce::ProgressBar progressBar{progress};
    double progress = 0.0;

    juce::String currentJobId;
    juce::String lastOutputUrl;
    bool isGenerating = false;

    void onGenerateClicked();
    void onRecordClicked();
    void onStopClicked();
    void onDownloadClicked();
    void pollGenerationStatus();

    void timerCallback() override;

    void setupUI();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenerationPanel)
};

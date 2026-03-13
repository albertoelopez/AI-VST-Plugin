#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"

class StudioPanel : public juce::Component,
                    private juce::Timer
{
public:
    explicit StudioPanel(AIVSTAudioProcessor& processor);
    ~StudioPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    AIVSTAudioProcessor& audioProcessor;

    juce::Label headerLabel;
    juce::Label statusLabel;
    juce::Label outputMeterLabel;

    juce::TextButton loadGeneratedButton{"Load Generated"};
    juce::TextButton refreshGeneratedButton{"Refresh List"};
    juce::TextButton loadRecordingButton{"Load Recording"};
    juce::TextButton testToneButton{"Test Tone"};
    juce::TextButton playPauseButton{"Play"};
    juce::TextButton stopButton{"Stop"};
    juce::TextButton normalizeButton{"Normalize"};
    juce::TextButton reverseButton{"Reverse"};

    juce::Slider gainSlider;
    juce::Slider positionSlider;
    juce::Label gainLabel;
    juce::Label positionLabel;
    juce::Label generatedSourceLabel;
    juce::ComboBox generatedSourceSelector;

    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> workingBuffer;
    juce::File previewFile;
    std::vector<HistoryItem> generatedHistoryItems;

    void loadGeneratedAudio();
    void loadRecordedAudio();
    void generateTestTone();
    void togglePlayPause();
    void stopPlayback();
    void normalizeAudio();
    void reverseAudio();

    bool writeWorkingBufferToTempFile();
    bool loadPreviewFile();
    void refreshGeneratedSources();

    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StudioPanel)
};

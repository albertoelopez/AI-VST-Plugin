#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "GenerationPanel.h"
#include "StemSeparationPanel.h"
#include "MixAnalysisPanel.h"
#include "StudioPanel.h"
#include "CustomLookAndFeel.h"

class AIVSTAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit AIVSTAudioProcessorEditor(AIVSTAudioProcessor&);
    ~AIVSTAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AIVSTAudioProcessor& audioProcessor;

    CustomLookAndFeel customLookAndFeel;

    juce::TabbedComponent tabbedComponent{juce::TabbedButtonBar::TabsAtTop};

    std::unique_ptr<GenerationPanel> generationPanel;
    std::unique_ptr<StemSeparationPanel> stemPanel;
    std::unique_ptr<MixAnalysisPanel> mixPanel;
    std::unique_ptr<StudioPanel> studioPanel;

    juce::Label titleLabel;
    juce::Label versionLabel;
    juce::Label statusLabel;
    juce::Label connectionStatusLabel;
    juce::TextButton retryButton{"Retry"};

    bool apiConnected = false;

    void updateConnectionStatus();
    void setUIEnabled(bool enabled);
    void timerCallback() override;
    void drawHeader(juce::Graphics& g, juce::Rectangle<int> bounds);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIVSTAudioProcessorEditor)
};

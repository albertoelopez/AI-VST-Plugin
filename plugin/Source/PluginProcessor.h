#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include "ApiClient.h"
#include "HistoryManager.h"

class AIVSTAudioProcessor : public juce::AudioProcessor,
                            public juce::ValueTree::Listener
{
public:
    AIVSTAudioProcessor();
    ~AIVSTAudioProcessor() override;
    using juce::AudioProcessor::processBlock;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    ApiClient& getApiClient() { return apiClient; }
    HistoryManager& getHistoryManager() { return historyManager; }

    juce::AudioBuffer<float>& getRecordedBuffer() { return recordedBuffer; }
    bool isRecording() const { return recording; }
    void startRecording();
    void stopRecording();

    void loadGeneratedAudio(const juce::URL& url);
    juce::AudioBuffer<float>& getGeneratedBuffer() { return generatedBuffer; }
    bool hasGeneratedAudio() const { return generatedBuffer.getNumSamples() > 0; }
    void startGeneratedPlayback();
    void stopGeneratedPlayback();
    bool isGeneratedPlaybackActive() const { return generatedPlaybackActive; }
    void setGeneratedPlaybackPositionSeconds(double seconds);
    double getGeneratedPlaybackPositionSeconds() const;
    double getGeneratedPlaybackLengthSeconds() const;
    void setGeneratedPlaybackGain(float gain) { generatedPlaybackGain = juce::jlimit(0.0f, 2.0f, gain); }
    float getGeneratedPlaybackGain() const { return generatedPlaybackGain; }
    float getLastOutputRms() const { return lastOutputRms.load(); }

    std::function<void(const juce::String&)> onStatusUpdate;

private:
    ApiClient apiClient;
    HistoryManager historyManager;

    juce::AudioBuffer<float> recordedBuffer;
    juce::AudioBuffer<float> generatedBuffer;
    int recordPosition = 0;
    bool recording = false;
    int generatedPlaybackPosition = 0;
    bool generatedPlaybackActive = false;
    float generatedPlaybackGain = 1.0f;
    std::atomic<float> lastOutputRms{0.0f};

    double currentSampleRate = 44100.0;

    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIVSTAudioProcessor)
};

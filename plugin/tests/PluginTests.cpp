#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>
#include "../Source/PluginProcessor.h"
#include "../Source/ApiClient.h"

TEST_CASE("AIVSTAudioProcessor initialization", "[processor]")
{
    AIVSTAudioProcessor processor;

    SECTION("has correct name")
    {
        REQUIRE(processor.getName() == JucePlugin_Name);
    }

    SECTION("accepts MIDI")
    {
        REQUIRE(processor.acceptsMidi() == true);
    }

    SECTION("produces MIDI")
    {
        REQUIRE(processor.producesMidi() == true);
    }

    SECTION("is not MIDI effect")
    {
        REQUIRE(processor.isMidiEffect() == false);
    }

    SECTION("has editor")
    {
        REQUIRE(processor.hasEditor() == true);
    }

    SECTION("has one program")
    {
        REQUIRE(processor.getNumPrograms() == 1);
    }
}

TEST_CASE("AIVSTAudioProcessor audio processing", "[processor][audio]")
{
    AIVSTAudioProcessor processor;

    SECTION("prepares for playback correctly")
    {
        processor.prepareToPlay(44100.0, 512);
        REQUIRE_NOTHROW(processor.releaseResources());
    }

    SECTION("processes stereo audio buffer")
    {
        processor.prepareToPlay(44100.0, 512);

        juce::AudioBuffer<float> buffer(2, 512);
        buffer.clear();

        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 512; ++i)
            {
                buffer.setSample(ch, i, 0.5f);
            }
        }

        juce::MidiBuffer midiBuffer;
        REQUIRE_NOTHROW(processor.processBlock(buffer, midiBuffer));
    }

    SECTION("supports stereo bus layout")
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(juce::AudioChannelSet::stereo());
        layout.outputBuses.add(juce::AudioChannelSet::stereo());
        REQUIRE(processor.isBusesLayoutSupported(layout) == true);
    }

    SECTION("supports mono bus layout")
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(juce::AudioChannelSet::mono());
        layout.outputBuses.add(juce::AudioChannelSet::mono());
        REQUIRE(processor.isBusesLayoutSupported(layout) == true);
    }
}

TEST_CASE("AIVSTAudioProcessor recording", "[processor][recording]")
{
    AIVSTAudioProcessor processor;
    processor.prepareToPlay(44100.0, 512);

    SECTION("starts and stops recording")
    {
        REQUIRE(processor.isRecording() == false);

        processor.startRecording();
        REQUIRE(processor.isRecording() == true);

        processor.stopRecording();
        REQUIRE(processor.isRecording() == false);
    }

    SECTION("records audio into buffer")
    {
        processor.startRecording();

        juce::AudioBuffer<float> buffer(2, 512);
        buffer.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 512; ++i)
            {
                buffer.setSample(ch, i, 0.5f);
            }
        }

        juce::MidiBuffer midiBuffer;
        processor.processBlock(buffer, midiBuffer);

        processor.stopRecording();

        auto& recordedBuffer = processor.getRecordedBuffer();
        REQUIRE(recordedBuffer.getNumSamples() == 512);
    }
}

TEST_CASE("AIVSTAudioProcessor state", "[processor][state]")
{
    AIVSTAudioProcessor processor;

    SECTION("saves and restores state")
    {
        juce::MemoryBlock stateData;
        processor.getStateInformation(stateData);

        REQUIRE(stateData.getSize() > 0);

        REQUIRE_NOTHROW(processor.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize())));
    }
}

TEST_CASE("ApiClient initialization", "[api]")
{
    ApiClient client("http://localhost:3000/api/v1");

    SECTION("has correct endpoint")
    {
        REQUIRE(client.getEndpoint() == "http://localhost:3000/api/v1");
    }

    SECTION("can change endpoint")
    {
        client.setEndpoint("http://api.example.com/v1");
        REQUIRE(client.getEndpoint() == "http://api.example.com/v1");
    }

    SECTION("starts disconnected")
    {
        REQUIRE(client.isConnected() == false);
    }
}

TEST_CASE("GenerationResult parsing", "[api][parsing]")
{
    SECTION("empty result has default values")
    {
        GenerationResult result;
        REQUIRE(result.success == false);
        REQUIRE(result.id.isEmpty());
        REQUIRE(result.status.isEmpty());
        REQUIRE(result.error.isEmpty());
    }
}

TEST_CASE("StemSeparationResult parsing", "[api][parsing]")
{
    SECTION("empty result has default values")
    {
        StemSeparationResult result;
        REQUIRE(result.success == false);
        REQUIRE(result.id.isEmpty());
        REQUIRE(result.vocalsUrl.isEmpty());
        REQUIRE(result.drumsUrl.isEmpty());
        REQUIRE(result.bassUrl.isEmpty());
        REQUIRE(result.melodyUrl.isEmpty());
        REQUIRE(result.otherUrl.isEmpty());
    }
}

TEST_CASE("MixAnalysisResult parsing", "[api][parsing]")
{
    SECTION("empty result has default values")
    {
        MixAnalysisResult result;
        REQUIRE(result.success == false);
        REQUIRE(result.loudness == 0.0f);
        REQUIRE(result.dynamicRange == 0.0f);
        REQUIRE(result.stereoWidth == 0.0f);
        REQUIRE(result.suggestions.isEmpty());
    }
}

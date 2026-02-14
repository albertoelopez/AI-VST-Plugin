#include "PluginProcessor.h"
#include "PluginEditor.h"

AIVSTAudioProcessor::AIVSTAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), false)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apiClient("http://localhost:3011/api/v1")
{
    formatManager.registerBasicFormats();
}

AIVSTAudioProcessor::~AIVSTAudioProcessor()
{
}

const juce::String AIVSTAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AIVSTAudioProcessor::acceptsMidi() const
{
    return true;
}

bool AIVSTAudioProcessor::producesMidi() const
{
    return true;
}

bool AIVSTAudioProcessor::isMidiEffect() const
{
    return false;
}

double AIVSTAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AIVSTAudioProcessor::getNumPrograms()
{
    return 1;
}

int AIVSTAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AIVSTAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String AIVSTAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void AIVSTAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void AIVSTAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    const int maxRecordingSeconds = 60;
    const int maxRecordingSamples = static_cast<int>(sampleRate * maxRecordingSeconds);
    recordedBuffer.setSize(2, maxRecordingSamples);
    recordedBuffer.clear();
    recordPosition = 0;

    juce::ignoreUnused(samplesPerBlock);
}

void AIVSTAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AIVSTAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();

    if (output != juce::AudioChannelSet::mono()
        && output != juce::AudioChannelSet::stereo())
        return false;

    // Standalone audition must work with no input device enabled.
    if (!input.isDisabled() && input != output)
        return false;

    return true;
}
#endif

void AIVSTAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    if (recording)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = juce::jmin(buffer.getNumChannels(), recordedBuffer.getNumChannels());

        if (recordPosition + numSamples <= recordedBuffer.getNumSamples())
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                recordedBuffer.copyFrom(ch, recordPosition, buffer, ch, 0, numSamples);
            }
            recordPosition += numSamples;
        }
        else
        {
            stopRecording();
            if (onStatusUpdate)
                onStatusUpdate("Recording buffer full");
        }
    }

    if (hasGeneratedAudio() && generatedPlaybackActive)
    {
        const int numSamples = buffer.getNumSamples();
        const int outputChannels = buffer.getNumChannels();
        const int generatedChannels = generatedBuffer.getNumChannels();
        const int remaining = generatedBuffer.getNumSamples() - generatedPlaybackPosition;
        const int availableSamples = juce::jmax(0, juce::jmin(numSamples, remaining));

        if (availableSamples > 0)
        {
            for (int ch = 0; ch < outputChannels; ++ch)
            {
                const int sourceChannel = generatedChannels > 0 ? juce::jmin(ch, generatedChannels - 1) : 0;
                buffer.addFrom(ch, 0, generatedBuffer, sourceChannel, generatedPlaybackPosition, availableSamples, generatedPlaybackGain);
            }

            generatedPlaybackPosition += availableSamples;
        }

        if (generatedPlaybackPosition >= generatedBuffer.getNumSamples())
        {
            generatedPlaybackActive = false;
            generatedPlaybackPosition = 0;
            if (onStatusUpdate)
                onStatusUpdate("Playback finished");
        }
    }

    if (buffer.getNumChannels() > 0 && buffer.getNumSamples() > 0)
        lastOutputRms.store(buffer.getRMSLevel(0, 0, buffer.getNumSamples()));
    else
        lastOutputRms.store(0.0f);

    juce::ignoreUnused(midiMessages);
}

bool AIVSTAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AIVSTAudioProcessor::createEditor()
{
    return new AIVSTAudioProcessorEditor(*this);
}

void AIVSTAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("AIVSTState");
    state.setProperty("apiEndpoint", apiClient.getEndpoint(), nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AIVSTAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));

    if (xml != nullptr)
    {
        juce::ValueTree state = juce::ValueTree::fromXml(*xml);
        if (state.isValid() && state.hasType("AIVSTState"))
        {
            juce::String endpoint = state.getProperty("apiEndpoint", "http://localhost:3011/api/v1");

            // Migrate legacy default endpoint used by older plugin builds.
            if (endpoint == "http://localhost:3000/api/v1")
                endpoint = "http://localhost:3011/api/v1";
            if (endpoint == "http://localhost:3001/api/v1")
                endpoint = "http://localhost:3011/api/v1";

            apiClient.setEndpoint(endpoint);
        }
    }
}

void AIVSTAudioProcessor::startRecording()
{
    recordPosition = 0;
    recordedBuffer.clear();
    recording = true;

    if (onStatusUpdate)
        onStatusUpdate("Recording started");
}

void AIVSTAudioProcessor::stopRecording()
{
    recording = false;
    recordedBuffer.setSize(recordedBuffer.getNumChannels(), recordPosition, true);

    if (onStatusUpdate)
        onStatusUpdate("Recording stopped: " + juce::String(recordPosition) + " samples");
}

void AIVSTAudioProcessor::loadGeneratedAudio(const juce::URL& url)
{
    auto inputStream = url.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress));

    if (inputStream != nullptr)
    {
        auto* reader = formatManager.createReaderFor(std::move(inputStream));

        if (reader != nullptr)
        {
            generatedBuffer.setSize(static_cast<int>(reader->numChannels),
                                    static_cast<int>(reader->lengthInSamples));
            reader->read(&generatedBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
            delete reader;
            generatedPlaybackPosition = 0;
            generatedPlaybackActive = false;

            if (onStatusUpdate)
                onStatusUpdate("Loaded generated audio: " + juce::String(generatedBuffer.getNumSamples()) + " samples");
        }
    }
}

void AIVSTAudioProcessor::startGeneratedPlayback()
{
    if (!hasGeneratedAudio())
        return;

    generatedPlaybackActive = true;
}

void AIVSTAudioProcessor::stopGeneratedPlayback()
{
    generatedPlaybackActive = false;
}

void AIVSTAudioProcessor::setGeneratedPlaybackPositionSeconds(double seconds)
{
    if (!hasGeneratedAudio())
        return;

    const int samplePos = static_cast<int>(seconds * currentSampleRate);
    generatedPlaybackPosition = juce::jlimit(0, juce::jmax(0, generatedBuffer.getNumSamples() - 1), samplePos);
}

double AIVSTAudioProcessor::getGeneratedPlaybackPositionSeconds() const
{
    if (currentSampleRate <= 0.0)
        return 0.0;

    return static_cast<double>(generatedPlaybackPosition) / currentSampleRate;
}

double AIVSTAudioProcessor::getGeneratedPlaybackLengthSeconds() const
{
    if (currentSampleRate <= 0.0)
        return 0.0;

    return static_cast<double>(generatedBuffer.getNumSamples()) / currentSampleRate;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AIVSTAudioProcessor();
}

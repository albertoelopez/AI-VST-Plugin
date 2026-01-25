#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

struct GenerationResult
{
    juce::String id;
    juce::String status;
    juce::String type;
    juce::String outputUrl;
    juce::String midiUrl;
    bool success = false;
    juce::String error;
};

struct StemSeparationResult
{
    juce::String id;
    juce::String vocalsUrl;
    juce::String drumsUrl;
    juce::String bassUrl;
    juce::String melodyUrl;
    juce::String otherUrl;
    juce::String vocalsMidiUrl;
    juce::String bassMidiUrl;
    juce::String otherMidiUrl;
    bool success = false;
    juce::String error;
};

struct MixSuggestion
{
    juce::String type;
    juce::String target;
    juce::String recommendation;
    juce::var parameters;
};

struct MixAnalysisResult
{
    float loudness = 0.0f;
    float dynamicRange = 0.0f;
    float stereoWidth = 0.0f;
    juce::Array<MixSuggestion> suggestions;
    bool success = false;
    juce::String error;
};

struct MixProcessResult
{
    juce::String id;
    juce::String status;
    float progress = 0.0f;
    juce::String outputUrl;
    bool success = false;
    juce::String error;
};

class ApiClient
{
public:
    explicit ApiClient(const juce::String& endpoint);
    ~ApiClient() = default;

    void setEndpoint(const juce::String& endpoint);
    juce::String getEndpoint() const { return apiEndpoint; }

    void generateMelody(const juce::String& prompt,
                        const juce::String& type,
                        const juce::String& key,
                        int tempo,
                        std::function<void(const GenerationResult&)> callback);

    void getGenerationStatus(const juce::String& id,
                             std::function<void(const GenerationResult&)> callback);

    void separateStems(const juce::File& audioFile,
                       std::function<void(const StemSeparationResult&)> callback);

    void getStemStatus(const juce::String& id,
                       std::function<void(const StemSeparationResult&)> callback);

    void analyzeMix(const juce::File& audioFile,
                    std::function<void(const MixAnalysisResult&)> callback);

    void processMix(const juce::File& audioFile,
                    bool eq, bool compression, bool stereo,
                    std::function<void(const MixProcessResult&)> callback);

    void getMixProcessStatus(const juce::String& id,
                             std::function<void(const MixProcessResult&)> callback);

    void downloadFile(const juce::String& url,
                      const juce::File& destination,
                      std::function<void(bool)> callback);

    bool isConnected() const { return connected; }

    void testConnection(std::function<void(bool)> callback);

private:
    juce::String apiEndpoint;
    bool connected = false;

    juce::var parseJsonResponse(const juce::String& response);
    GenerationResult parseGenerationResult(const juce::var& json);
    StemSeparationResult parseStemResult(const juce::var& json);
    MixAnalysisResult parseMixResult(const juce::var& json);
    MixProcessResult parseMixProcessResult(const juce::var& json);

    void makeGetRequest(const juce::String& path,
                        std::function<void(const juce::String&, bool)> callback);

    void makePostRequest(const juce::String& path,
                         const juce::var& body,
                         std::function<void(const juce::String&, bool)> callback);

    void makeFileUploadRequest(const juce::String& path,
                               const juce::File& file,
                               std::function<void(const juce::String&, bool)> callback);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApiClient)
};

#include "ApiClient.h"

namespace
{
juce::String normaliseEndpoint(juce::String endpoint)
{
    endpoint = endpoint.trim();

    while (endpoint.endsWithChar('/'))
        endpoint = endpoint.dropLastCharacters(1);

    if (endpoint.contains("localhost:3000"))
        endpoint = endpoint.replace("localhost:3000", "localhost:3011");
    if (endpoint.contains("localhost:3001"))
        endpoint = endpoint.replace("localhost:3001", "localhost:3011");

    if (endpoint.contains("127.0.0.1:3000"))
        endpoint = endpoint.replace("127.0.0.1:3000", "127.0.0.1:3011");
    if (endpoint.contains("127.0.0.1:3001"))
        endpoint = endpoint.replace("127.0.0.1:3001", "127.0.0.1:3011");

    if (!endpoint.endsWithIgnoreCase("/api/v1"))
    {
        if (endpoint.endsWithIgnoreCase("/api"))
            endpoint += "/v1";
        else
            endpoint += "/api/v1";
    }

    return endpoint;
}

juce::String extractApiError(const juce::DynamicObject* obj)
{
    if (obj == nullptr)
        return {};

    auto error = obj->getProperty("error");
    if (error.isObject())
    {
        auto* errorObj = error.getDynamicObject();
        if (errorObj != nullptr)
        {
            auto message = errorObj->getProperty("message").toString();
            if (message.isNotEmpty())
                return message;
        }
    }

    auto topLevelMessage = obj->getProperty("message").toString();
    if (topLevelMessage.isNotEmpty())
        return topLevelMessage;

    auto topLevelError = obj->getProperty("error").toString();
    if (topLevelError.isNotEmpty())
        return topLevelError;

    return {};
}
}

ApiClient::ApiClient(const juce::String& endpoint)
    : apiEndpoint(normaliseEndpoint(endpoint))
{
}

void ApiClient::setEndpoint(const juce::String& endpoint)
{
    apiEndpoint = normaliseEndpoint(endpoint);
}

void ApiClient::generateMelody(const juce::String& prompt,
                                const juce::String& type,
                                const juce::String& key,
                                int tempo,
                                std::function<void(const GenerationResult&)> callback)
{
    juce::DynamicObject::Ptr body = new juce::DynamicObject();
    body->setProperty("prompt", prompt);
    body->setProperty("type", type);

    juce::DynamicObject::Ptr params = new juce::DynamicObject();
    params->setProperty("key", key);
    params->setProperty("tempo", tempo);
    body->setProperty("parameters", juce::var(params.get()));

    makePostRequest("/generations", juce::var(body.get()),
        [this, callback](const juce::String& response, bool success)
        {
            GenerationResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseGenerationResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::getGenerationStatus(const juce::String& id,
                                     std::function<void(const GenerationResult&)> callback)
{
    makeGetRequest("/generations/" + id,
        [this, callback](const juce::String& response, bool success)
        {
            GenerationResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseGenerationResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::separateStems(const juce::File& audioFile,
                               std::function<void(const StemSeparationResult&)> callback)
{
    makeFileUploadRequest("/stems/separate", audioFile,
        [this, callback](const juce::String& response, bool success)
        {
            StemSeparationResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseStemResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::getStemStatus(const juce::String& id,
                               std::function<void(const StemSeparationResult&)> callback)
{
    makeGetRequest("/stems/" + id,
        [this, callback](const juce::String& response, bool success)
        {
            StemSeparationResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseStemResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::analyzeMix(const juce::File& audioFile,
                            std::function<void(const MixAnalysisResult&)> callback)
{
    makeFileUploadRequest("/mix/analyze", audioFile,
        [this, callback](const juce::String& response, bool success)
        {
            MixAnalysisResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseMixResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::processMix(const juce::File& audioFile,
                            bool eq, bool compression, bool stereo,
                            std::function<void(const MixProcessResult&)> callback)
{
    juce::String queryParams = "?eq=" + juce::String(eq ? "true" : "false") +
                               "&compression=" + juce::String(compression ? "true" : "false") +
                               "&stereo=" + juce::String(stereo ? "true" : "false");

    makeFileUploadRequest("/mix/process" + queryParams, audioFile,
        [this, callback](const juce::String& response, bool success)
        {
            MixProcessResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseMixProcessResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::getMixProcessStatus(const juce::String& id,
                                     std::function<void(const MixProcessResult&)> callback)
{
    makeGetRequest("/mix/" + id,
        [this, callback](const juce::String& response, bool success)
        {
            MixProcessResult result;
            if (success)
            {
                auto json = parseJsonResponse(response);
                result = parseMixProcessResult(json);
            }
            else
            {
                result.success = false;
                result.error = "Network request failed";
            }

            juce::MessageManager::callAsync([callback, result]()
            {
                callback(result);
            });
        });
}

void ApiClient::testConnection(std::function<void(bool)> callback)
{
    makeGetRequest("/health",
        [this, callback](const juce::String& response, bool success)
        {
            connected = success && response.contains("ok");

            juce::MessageManager::callAsync([callback, connected = this->connected]()
            {
                callback(connected);
            });
        });
}

juce::var ApiClient::parseJsonResponse(const juce::String& response)
{
    return juce::JSON::parse(response);
}

GenerationResult ApiClient::parseGenerationResult(const juce::var& json)
{
    GenerationResult result;

    if (json.isObject())
    {
        auto* obj = json.getDynamicObject();
        if (obj != nullptr)
        {
            result.success = obj->getProperty("success");

            auto data = obj->getProperty("data");
            if (data.isObject())
            {
                auto* dataObj = data.getDynamicObject();
                if (dataObj != nullptr)
                {
                    result.id = dataObj->getProperty("id").toString();
                    result.status = dataObj->getProperty("status").toString();
                    result.type = dataObj->getProperty("type").toString();
                    result.outputUrl = dataObj->getProperty("outputUrl").toString();
                    result.midiUrl = dataObj->getProperty("midiUrl").toString();
                }
            }

            auto error = obj->getProperty("error");
            if (error.isObject())
            {
                auto* errorObj = error.getDynamicObject();
                if (errorObj != nullptr)
                {
                    result.error = errorObj->getProperty("message").toString();
                }
            }

            if (result.error.isEmpty())
                result.error = extractApiError(obj);
        }
    }

    return result;
}

StemSeparationResult ApiClient::parseStemResult(const juce::var& json)
{
    StemSeparationResult result;

    if (json.isObject())
    {
        auto* obj = json.getDynamicObject();
        if (obj != nullptr)
        {
            result.success = obj->getProperty("success");

            auto data = obj->getProperty("data");
            if (data.isObject())
            {
                auto* dataObj = data.getDynamicObject();
                if (dataObj != nullptr)
                {
                    result.id = dataObj->getProperty("id").toString();
                    result.vocalsUrl = dataObj->getProperty("vocals").toString();
                    result.drumsUrl = dataObj->getProperty("drums").toString();
                    result.bassUrl = dataObj->getProperty("bass").toString();
                    result.melodyUrl = dataObj->getProperty("melody").toString();
                    result.otherUrl = dataObj->getProperty("other").toString();

                    auto midi = dataObj->getProperty("midi");
                    if (midi.isObject())
                    {
                        auto* midiObj = midi.getDynamicObject();
                        if (midiObj != nullptr)
                        {
                            result.vocalsMidiUrl = midiObj->getProperty("vocals").toString();
                            result.bassMidiUrl = midiObj->getProperty("bass").toString();
                            result.otherMidiUrl = midiObj->getProperty("other").toString();
                        }
                    }
                }
            }

            if (!result.success)
                result.error = extractApiError(obj);
        }
    }

    return result;
}

MixAnalysisResult ApiClient::parseMixResult(const juce::var& json)
{
    MixAnalysisResult result;

    if (json.isObject())
    {
        auto* obj = json.getDynamicObject();
        if (obj != nullptr)
        {
            result.success = obj->getProperty("success");

            auto data = obj->getProperty("data");
            if (data.isObject())
            {
                auto* dataObj = data.getDynamicObject();
                if (dataObj != nullptr)
                {
                    result.loudness = static_cast<float>(dataObj->getProperty("loudness"));
                    result.dynamicRange = static_cast<float>(dataObj->getProperty("dynamicRange"));
                    result.stereoWidth = static_cast<float>(dataObj->getProperty("stereoWidth"));

                    auto suggestions = dataObj->getProperty("suggestions");
                    if (suggestions.isArray())
                    {
                        for (int i = 0; i < suggestions.size(); ++i)
                        {
                            auto suggestionVar = suggestions[i];
                            if (suggestionVar.isObject())
                            {
                                auto* suggObj = suggestionVar.getDynamicObject();
                                if (suggObj != nullptr)
                                {
                                    MixSuggestion suggestion;
                                    suggestion.type = suggObj->getProperty("type").toString();
                                    suggestion.target = suggObj->getProperty("target").toString();
                                    suggestion.recommendation = suggObj->getProperty("recommendation").toString();
                                    suggestion.parameters = suggObj->getProperty("parameters");
                                    result.suggestions.add(suggestion);
                                }
                            }
                        }
                    }
                }
            }

            if (!result.success)
                result.error = extractApiError(obj);
        }
    }

    return result;
}

MixProcessResult ApiClient::parseMixProcessResult(const juce::var& json)
{
    MixProcessResult result;

    if (json.isObject())
    {
        auto* obj = json.getDynamicObject();
        if (obj != nullptr)
        {
            result.success = obj->getProperty("success");

            auto data = obj->getProperty("data");
            if (data.isObject())
            {
                auto* dataObj = data.getDynamicObject();
                if (dataObj != nullptr)
                {
                    result.id = dataObj->getProperty("id").toString();
                    result.status = dataObj->getProperty("status").toString();
                    result.progress = static_cast<float>(dataObj->getProperty("progress"));
                    result.outputUrl = dataObj->getProperty("outputUrl").toString();
                }
            }

            auto error = obj->getProperty("error");
            if (error.isObject())
            {
                auto* errorObj = error.getDynamicObject();
                if (errorObj != nullptr)
                {
                    result.error = errorObj->getProperty("message").toString();
                }
            }

            if (result.error.isEmpty())
                result.error = extractApiError(obj);
        }
    }

    return result;
}

void ApiClient::makeGetRequest(const juce::String& path,
                                std::function<void(const juce::String&, bool)> callback)
{
    juce::URL url(apiEndpoint + path);

    std::thread([url, callback]()
    {
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs(10000);

        auto stream = url.createInputStream(options);

        if (stream != nullptr)
        {
            juce::String response = stream->readEntireStreamAsString();
            callback(response, true);
        }
        else
        {
            callback("", false);
        }
    }).detach();
}

void ApiClient::makePostRequest(const juce::String& path,
                                 const juce::var& body,
                                 std::function<void(const juce::String&, bool)> callback)
{
    juce::String jsonBody = juce::JSON::toString(body);
    juce::URL url(apiEndpoint + path);
    url = url.withPOSTData(jsonBody);

    std::cout << "POST Request to: " << url.toString(true).toStdString() << std::endl;
    std::cout << "Body: " << jsonBody.toStdString() << std::endl;

    std::thread([url, callback]()
    {
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
            .withConnectionTimeoutMs(30000)
            .withExtraHeaders("Content-Type: application/json")
            .withNumRedirectsToFollow(5);

        auto stream = url.createInputStream(options);

        if (stream != nullptr)
        {
            juce::String response = stream->readEntireStreamAsString();
            std::cout << "Response: " << response.toStdString() << std::endl;
            callback(response, true);
        }
        else
        {
            std::cout << "HTTP Request failed - stream is nullptr" << std::endl;
            callback("", false);
        }
    }).detach();
}

void ApiClient::makeFileUploadRequest(const juce::String& path,
                                       const juce::File& file,
                                       std::function<void(const juce::String&, bool)> callback)
{
    juce::URL url(apiEndpoint + path);
    url = url.withFileToUpload("file", file, "audio/wav");

    std::thread([url, callback]()
    {
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
            .withConnectionTimeoutMs(60000);

        auto stream = url.createInputStream(options);

        if (stream != nullptr)
        {
            juce::String response = stream->readEntireStreamAsString();
            callback(response, true);
        }
        else
        {
            callback("", false);
        }
    }).detach();
}

void ApiClient::downloadFile(const juce::String& url,
                              const juce::File& destination,
                              std::function<void(bool)> callback)
{
    std::thread([url, destination, callback]()
    {
        juce::URL downloadUrl(url);
        auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs(60000);

        auto stream = downloadUrl.createInputStream(options);

        bool success = false;
        if (stream != nullptr)
        {
            juce::FileOutputStream outputStream(destination);
            if (outputStream.openedOk())
            {
                juce::int64 bytesWritten = outputStream.writeFromInputStream(*stream, -1);
                success = (bytesWritten > 0);
            }
        }

        juce::MessageManager::callAsync([callback, success]()
        {
            callback(success);
        });
    }).detach();
}

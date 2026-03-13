#include <iostream>
#include "ApiClient.h"
#include "HistoryManager.h"

namespace
{
int failures = 0;

void expect(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << std::endl;
        ++failures;
    }
}

void testDefaultApiStructures()
{
    GenerationResult generation;
    expect(!generation.success, "GenerationResult.success should default to false");
    expect(generation.id.isEmpty(), "GenerationResult.id should default empty");
    expect(generation.status.isEmpty(), "GenerationResult.status should default empty");
    expect(generation.error.isEmpty(), "GenerationResult.error should default empty");

    StemSeparationResult stems;
    expect(!stems.success, "StemSeparationResult.success should default to false");
    expect(stems.vocalsUrl.isEmpty(), "StemSeparationResult.vocalsUrl should default empty");
    expect(stems.drumsUrl.isEmpty(), "StemSeparationResult.drumsUrl should default empty");
    expect(stems.bassUrl.isEmpty(), "StemSeparationResult.bassUrl should default empty");
    expect(stems.otherUrl.isEmpty(), "StemSeparationResult.otherUrl should default empty");

    MixAnalysisResult mix;
    expect(!mix.success, "MixAnalysisResult.success should default to false");
    expect(mix.loudness == 0.0f, "MixAnalysisResult.loudness should default to 0");
    expect(mix.dynamicRange == 0.0f, "MixAnalysisResult.dynamicRange should default to 0");
    expect(mix.stereoWidth == 0.0f, "MixAnalysisResult.stereoWidth should default to 0");
    expect(mix.suggestions.isEmpty(), "MixAnalysisResult.suggestions should default empty");
}

void testHistoryItemJsonRoundTrip()
{
    HistoryItem input;
    input.id = "item-1";
    input.type = HistoryItemType::Generation;
    input.timestamp = juce::Time::getCurrentTime();
    input.name = "Generated Loop";
    input.description = "Lo-fi melody";
    input.prompt = "warm lo-fi keys";
    input.generationType = "melody";
    input.key = "C";
    input.tempo = 95;
    input.outputUrl = "/audio/out.wav";
    input.midiUrl = "/audio/out.mid";

    const auto output = HistoryItem::fromJson(input.toJson());
    expect(output.id == input.id, "HistoryItem round-trip should preserve id");
    expect(output.type == input.type, "HistoryItem round-trip should preserve type");
    expect(output.name == input.name, "HistoryItem round-trip should preserve name");
    expect(output.prompt == input.prompt, "HistoryItem round-trip should preserve prompt");
    expect(output.tempo == input.tempo, "HistoryItem round-trip should preserve tempo");
    expect(output.outputUrl == input.outputUrl, "HistoryItem round-trip should preserve outputUrl");
}

void testHistoryManagerCoreOperations()
{
    HistoryManager manager;
    manager.clearAll();
    expect(manager.getAllItems().empty(), "HistoryManager should start empty after clearAll");

    HistoryItem first;
    first.id = "first";
    first.type = HistoryItemType::Generation;
    first.name = "First";
    first.prompt = "first prompt";

    HistoryItem second;
    second.id = "second";
    second.type = HistoryItemType::StemSeparation;
    second.name = "Second";
    second.sourceFileName = "song.wav";

    manager.addItem(first);
    manager.addItem(second);

    const auto all = manager.getAllItems();
    expect(all.size() == 2, "HistoryManager should contain two items after add");
    expect(all.front().id == "second", "HistoryManager should keep newest items first");
    expect(manager.getItemsByType(HistoryItemType::Generation).size() == 1,
           "HistoryManager getItemsByType should filter correctly");
    expect(manager.search("song").size() == 1, "HistoryManager search should match sourceFileName");
    expect(manager.getItemById("first") != nullptr, "HistoryManager getItemById should find existing item");

    manager.removeItem("first");
    expect(manager.getItemById("first") == nullptr, "HistoryManager removeItem should remove existing item");
    expect(manager.getAllItems().size() == 1, "HistoryManager should contain one item after remove");

    manager.clearAll();
    expect(manager.getAllItems().empty(), "HistoryManager clearAll should remove all items");
}
}

int main()
{
    testDefaultApiStructures();
    testHistoryItemJsonRoundTrip();
    testHistoryManagerCoreOperations();

    if (failures == 0)
    {
        std::cout << "[PASS] All plugin tests passed" << std::endl;
        return 0;
    }

    std::cerr << "[FAIL] " << failures << " plugin test(s) failed" << std::endl;
    return 1;
}

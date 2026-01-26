#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <vector>
#include <functional>

enum class HistoryItemType
{
    Generation,
    StemSeparation,
    MixAnalysis
};

struct HistoryItem
{
    juce::String id;
    HistoryItemType type;
    juce::Time timestamp;
    juce::String name;
    juce::String description;

    juce::String prompt;
    juce::String generationType;
    juce::String key;
    int tempo = 120;

    juce::String sourceFileName;
    juce::String outputUrl;
    juce::String midiUrl;

    juce::String vocalsUrl;
    juce::String drumsUrl;
    juce::String bassUrl;
    juce::String otherUrl;
    juce::String vocalsMidiUrl;
    juce::String bassMidiUrl;
    juce::String otherMidiUrl;

    float loudness = 0.0f;
    float dynamicRange = 0.0f;
    float stereoWidth = 0.0f;
    juce::String mixOutputUrl;

    juce::var toJson() const;
    static HistoryItem fromJson(const juce::var& json);

    juce::String getTypeString() const;
    juce::String getDisplayName() const;
};

class HistoryManager
{
public:
    HistoryManager();
    ~HistoryManager() = default;

    void addItem(const HistoryItem& item);
    void removeItem(const juce::String& id);
    void clearAll();

    std::vector<HistoryItem> getAllItems() const;
    std::vector<HistoryItem> getItemsByType(HistoryItemType type) const;
    std::vector<HistoryItem> search(const juce::String& query) const;

    HistoryItem* getItemById(const juce::String& id);

    void save();
    void load();

    std::function<void()> onHistoryChanged;

private:
    std::vector<HistoryItem> items;
    juce::File historyFile;

    juce::File getHistoryFilePath() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HistoryManager)
};

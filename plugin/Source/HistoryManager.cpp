#include "HistoryManager.h"

juce::var HistoryItem::toJson() const
{
    auto obj = new juce::DynamicObject();

    obj->setProperty("id", id);
    obj->setProperty("type", static_cast<int>(type));
    obj->setProperty("timestamp", timestamp.toMilliseconds());
    obj->setProperty("name", name);
    obj->setProperty("description", description);

    obj->setProperty("prompt", prompt);
    obj->setProperty("generationType", generationType);
    obj->setProperty("key", key);
    obj->setProperty("tempo", tempo);

    obj->setProperty("sourceFileName", sourceFileName);
    obj->setProperty("outputUrl", outputUrl);
    obj->setProperty("midiUrl", midiUrl);

    obj->setProperty("vocalsUrl", vocalsUrl);
    obj->setProperty("drumsUrl", drumsUrl);
    obj->setProperty("bassUrl", bassUrl);
    obj->setProperty("otherUrl", otherUrl);
    obj->setProperty("vocalsMidiUrl", vocalsMidiUrl);
    obj->setProperty("bassMidiUrl", bassMidiUrl);
    obj->setProperty("otherMidiUrl", otherMidiUrl);

    obj->setProperty("loudness", loudness);
    obj->setProperty("dynamicRange", dynamicRange);
    obj->setProperty("stereoWidth", stereoWidth);
    obj->setProperty("mixOutputUrl", mixOutputUrl);

    return juce::var(obj);
}

HistoryItem HistoryItem::fromJson(const juce::var& json)
{
    HistoryItem item;

    item.id = json.getProperty("id", "").toString();
    item.type = static_cast<HistoryItemType>(static_cast<int>(json.getProperty("type", 0)));
    item.timestamp = juce::Time(static_cast<juce::int64>(json.getProperty("timestamp", 0)));
    item.name = json.getProperty("name", "").toString();
    item.description = json.getProperty("description", "").toString();

    item.prompt = json.getProperty("prompt", "").toString();
    item.generationType = json.getProperty("generationType", "").toString();
    item.key = json.getProperty("key", "").toString();
    item.tempo = static_cast<int>(json.getProperty("tempo", 120));

    item.sourceFileName = json.getProperty("sourceFileName", "").toString();
    item.outputUrl = json.getProperty("outputUrl", "").toString();
    item.midiUrl = json.getProperty("midiUrl", "").toString();

    item.vocalsUrl = json.getProperty("vocalsUrl", "").toString();
    item.drumsUrl = json.getProperty("drumsUrl", "").toString();
    item.bassUrl = json.getProperty("bassUrl", "").toString();
    item.otherUrl = json.getProperty("otherUrl", "").toString();
    item.vocalsMidiUrl = json.getProperty("vocalsMidiUrl", "").toString();
    item.bassMidiUrl = json.getProperty("bassMidiUrl", "").toString();
    item.otherMidiUrl = json.getProperty("otherMidiUrl", "").toString();

    item.loudness = static_cast<float>(json.getProperty("loudness", 0.0));
    item.dynamicRange = static_cast<float>(json.getProperty("dynamicRange", 0.0));
    item.stereoWidth = static_cast<float>(json.getProperty("stereoWidth", 0.0));
    item.mixOutputUrl = json.getProperty("mixOutputUrl", "").toString();

    return item;
}

juce::String HistoryItem::getTypeString() const
{
    switch (type)
    {
        case HistoryItemType::Generation: return "Generation";
        case HistoryItemType::StemSeparation: return "Stems";
        case HistoryItemType::MixAnalysis: return "Mix";
        default: return "Unknown";
    }
}

juce::String HistoryItem::getDisplayName() const
{
    if (name.isNotEmpty())
        return name;

    switch (type)
    {
        case HistoryItemType::Generation:
            return prompt.substring(0, 30) + (prompt.length() > 30 ? "..." : "");
        case HistoryItemType::StemSeparation:
            return sourceFileName.isNotEmpty() ? sourceFileName : "Stem Separation";
        case HistoryItemType::MixAnalysis:
            return sourceFileName.isNotEmpty() ? sourceFileName : "Mix Analysis";
        default:
            return "Unknown";
    }
}

HistoryManager::HistoryManager()
{
    historyFile = getHistoryFilePath();
    load();
}

juce::File HistoryManager::getHistoryFilePath() const
{
    auto appDataDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                          .getChildFile("AIVST");

    if (!appDataDir.exists())
        appDataDir.createDirectory();

    return appDataDir.getChildFile("history.json");
}

void HistoryManager::addItem(const HistoryItem& item)
{
    items.insert(items.begin(), item);

    if (items.size() > 100)
        items.pop_back();

    save();

    if (onHistoryChanged)
        onHistoryChanged();
}

void HistoryManager::removeItem(const juce::String& id)
{
    items.erase(
        std::remove_if(items.begin(), items.end(),
            [&id](const HistoryItem& item) { return item.id == id; }),
        items.end());

    save();

    if (onHistoryChanged)
        onHistoryChanged();
}

void HistoryManager::clearAll()
{
    items.clear();
    save();

    if (onHistoryChanged)
        onHistoryChanged();
}

std::vector<HistoryItem> HistoryManager::getAllItems() const
{
    return items;
}

std::vector<HistoryItem> HistoryManager::getItemsByType(HistoryItemType type) const
{
    std::vector<HistoryItem> filtered;
    for (const auto& item : items)
    {
        if (item.type == type)
            filtered.push_back(item);
    }
    return filtered;
}

std::vector<HistoryItem> HistoryManager::search(const juce::String& query) const
{
    if (query.isEmpty())
        return items;

    auto lowerQuery = query.toLowerCase();
    std::vector<HistoryItem> results;

    for (const auto& item : items)
    {
        bool matches = item.name.toLowerCase().contains(lowerQuery) ||
                       item.description.toLowerCase().contains(lowerQuery) ||
                       item.prompt.toLowerCase().contains(lowerQuery) ||
                       item.sourceFileName.toLowerCase().contains(lowerQuery) ||
                       item.getTypeString().toLowerCase().contains(lowerQuery);

        if (matches)
            results.push_back(item);
    }

    return results;
}

HistoryItem* HistoryManager::getItemById(const juce::String& id)
{
    for (auto& item : items)
    {
        if (item.id == id)
            return &item;
    }
    return nullptr;
}

void HistoryManager::save()
{
    juce::Array<juce::var> jsonArray;
    for (const auto& item : items)
    {
        jsonArray.add(item.toJson());
    }

    auto jsonString = juce::JSON::toString(juce::var(jsonArray));
    historyFile.replaceWithText(jsonString);
}

void HistoryManager::load()
{
    items.clear();

    if (!historyFile.existsAsFile())
        return;

    auto jsonString = historyFile.loadFileAsString();
    auto parsed = juce::JSON::parse(jsonString);

    if (parsed.isArray())
    {
        for (int i = 0; i < parsed.size(); ++i)
        {
            items.push_back(HistoryItem::fromJson(parsed[i]));
        }
    }
}

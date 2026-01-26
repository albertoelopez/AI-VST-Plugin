#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "HistoryManager.h"

class HistoryListModel : public juce::ListBoxModel
{
public:
    HistoryListModel() = default;

    void setItems(const std::vector<HistoryItem>& newItems) { items = newItems; }
    const std::vector<HistoryItem>& getItems() const { return items; }

    int getNumRows() override { return static_cast<int>(items.size()); }

    void paintListBoxItem(int rowNumber, juce::Graphics& g,
                          int width, int height, bool rowIsSelected) override;

    juce::Component* refreshComponentForRow(int rowNumber, bool isRowSelected,
                                            juce::Component* existingComponent) override;

    std::function<void(int, const HistoryItem&)> onItemSelected;
    std::function<void(int, const HistoryItem&)> onItemDoubleClicked;
    std::function<void(int, const HistoryItem&)> onDeleteClicked;

private:
    std::vector<HistoryItem> items;
};

class HistoryItemComponent : public juce::Component
{
public:
    HistoryItemComponent(HistoryListModel& model);

    void setRowAndItem(int row, const HistoryItem& item, bool selected);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;

private:
    HistoryListModel& listModel;
    int rowNumber = 0;
    HistoryItem currentItem;
    bool isSelected = false;

    juce::Label typeLabel;
    juce::Label nameLabel;
    juce::Label dateLabel;
    juce::TextButton deleteButton{"X"};
    juce::TextButton useButton{"Use"};
};

class HistoryPanel : public juce::Component,
                     public juce::TextEditor::Listener
{
public:
    explicit HistoryPanel(HistoryManager& historyMgr);
    ~HistoryPanel() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

    void refreshList();
    void setFilter(HistoryItemType type);
    void clearFilter();

    std::function<void(const HistoryItem&)> onItemSelected;
    std::function<void(const HistoryItem&)> onUseItem;

private:
    HistoryManager& historyManager;

    juce::TextEditor searchBox;
    juce::ComboBox filterComboBox;
    juce::TextButton clearButton{"Clear All"};

    juce::ListBox historyList;
    HistoryListModel listModel;

    std::optional<HistoryItemType> currentFilter;

    void textEditorTextChanged(juce::TextEditor& editor) override;
    void updateList();
    void applyDarkTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HistoryPanel)
};

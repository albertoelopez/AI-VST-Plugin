#include "HistoryPanel.h"

void HistoryListModel::paintListBoxItem(int rowNumber, juce::Graphics& g,
                                         int width, int height, bool rowIsSelected)
{
    juce::ignoreUnused(rowNumber, g, width, height, rowIsSelected);
}

juce::Component* HistoryListModel::refreshComponentForRow(int rowNumber, bool isRowSelected,
                                                           juce::Component* existingComponent)
{
    if (rowNumber < 0 || rowNumber >= static_cast<int>(items.size()))
    {
        delete existingComponent;
        return nullptr;
    }

    auto* component = dynamic_cast<HistoryItemComponent*>(existingComponent);
    if (component == nullptr)
        component = new HistoryItemComponent(*this);

    component->setRowAndItem(rowNumber, items[static_cast<size_t>(rowNumber)], isRowSelected);
    return component;
}

HistoryItemComponent::HistoryItemComponent(HistoryListModel& model)
    : listModel(model)
{
    typeLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    typeLabel.setColour(juce::Label::textColourId, juce::Colour(0xff22d3ee));
    addAndMakeVisible(typeLabel);

    nameLabel.setFont(juce::Font(13.0f));
    nameLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff8fafc));
    addAndMakeVisible(nameLabel);

    dateLabel.setFont(juce::Font(10.0f));
    dateLabel.setColour(juce::Label::textColourId, juce::Colour(0xff64748b));
    addAndMakeVisible(dateLabel);

    deleteButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffef4444));
    deleteButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    deleteButton.onClick = [this]()
    {
        if (listModel.onDeleteClicked)
            listModel.onDeleteClicked(rowNumber, currentItem);
    };
    addAndMakeVisible(deleteButton);

    useButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff6366f1));
    useButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    useButton.onClick = [this]()
    {
        if (listModel.onItemDoubleClicked)
            listModel.onItemDoubleClicked(rowNumber, currentItem);
    };
    addAndMakeVisible(useButton);
}

void HistoryItemComponent::setRowAndItem(int row, const HistoryItem& item, bool selected)
{
    rowNumber = row;
    currentItem = item;
    isSelected = selected;

    typeLabel.setText(item.getTypeString(), juce::dontSendNotification);
    nameLabel.setText(item.getDisplayName(), juce::dontSendNotification);

    auto timeStr = item.timestamp.formatted("%Y-%m-%d %H:%M");
    dateLabel.setText(timeStr, juce::dontSendNotification);

    repaint();
}

void HistoryItemComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    if (isSelected)
    {
        g.setColour(juce::Colour(0xff6366f1).withAlpha(0.3f));
        g.fillRoundedRectangle(bounds.reduced(2), 6.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xff1a1a2e));
        g.fillRoundedRectangle(bounds.reduced(2), 6.0f);
    }

    g.setColour(juce::Colour(0xff2a2a4a));
    g.drawRoundedRectangle(bounds.reduced(2), 6.0f, 1.0f);
}

void HistoryItemComponent::resized()
{
    auto bounds = getLocalBounds().reduced(8, 4);

    auto rightArea = bounds.removeFromRight(100);
    deleteButton.setBounds(rightArea.removeFromRight(30).reduced(2));
    rightArea.removeFromRight(4);
    useButton.setBounds(rightArea.reduced(2));

    auto leftArea = bounds;
    auto topRow = leftArea.removeFromTop(18);
    typeLabel.setBounds(topRow.removeFromLeft(80));
    dateLabel.setBounds(topRow);

    nameLabel.setBounds(leftArea);
}

void HistoryItemComponent::mouseDown(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    if (listModel.onItemSelected)
        listModel.onItemSelected(rowNumber, currentItem);
}

void HistoryItemComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    if (listModel.onItemDoubleClicked)
        listModel.onItemDoubleClicked(rowNumber, currentItem);
}

HistoryPanel::HistoryPanel(HistoryManager& historyMgr)
    : historyManager(historyMgr)
{
    searchBox.setTextToShowWhenEmpty("Search history...", juce::Colour(0xff64748b));
    searchBox.addListener(this);
    addAndMakeVisible(searchBox);

    filterComboBox.addItem("All Types", 1);
    filterComboBox.addItem("Generation", 2);
    filterComboBox.addItem("Stems", 3);
    filterComboBox.addItem("Mix", 4);
    filterComboBox.setSelectedId(1);
    filterComboBox.onChange = [this]()
    {
        int selected = filterComboBox.getSelectedId();
        if (selected == 1)
            clearFilter();
        else if (selected == 2)
            setFilter(HistoryItemType::Generation);
        else if (selected == 3)
            setFilter(HistoryItemType::StemSeparation);
        else if (selected == 4)
            setFilter(HistoryItemType::MixAnalysis);
    };
    addAndMakeVisible(filterComboBox);

    clearButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffef4444));
    clearButton.onClick = [this]()
    {
        auto result = juce::AlertWindow::showOkCancelBox(
            juce::AlertWindow::WarningIcon,
            "Clear History",
            "Are you sure you want to clear all history? This cannot be undone.",
            "Clear", "Cancel", nullptr, nullptr);

        if (result)
        {
            historyManager.clearAll();
            updateList();
        }
    };
    addAndMakeVisible(clearButton);

    historyList.setModel(&listModel);
    historyList.setRowHeight(50);
    historyList.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(historyList);

    listModel.onItemSelected = [this](int row, const HistoryItem& item)
    {
        juce::ignoreUnused(row);
        historyList.selectRow(row);
        if (onItemSelected)
            onItemSelected(item);
    };

    listModel.onItemDoubleClicked = [this](int row, const HistoryItem& item)
    {
        juce::ignoreUnused(row);
        if (onUseItem)
            onUseItem(item);
    };

    listModel.onDeleteClicked = [this](int row, const HistoryItem& item)
    {
        juce::ignoreUnused(row);
        historyManager.removeItem(item.id);
        updateList();
    };

    historyManager.onHistoryChanged = [this]() { updateList(); };

    applyDarkTheme();
    updateList();
}

void HistoryPanel::applyDarkTheme()
{
    auto surfaceColour = juce::Colour(0xff1a1a2e);
    auto textColour = juce::Colour(0xfff8fafc);

    searchBox.setColour(juce::TextEditor::backgroundColourId, surfaceColour);
    searchBox.setColour(juce::TextEditor::textColourId, textColour);
    searchBox.setColour(juce::TextEditor::outlineColourId, surfaceColour.brighter(0.2f));
}

void HistoryPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0f0f1a));

    auto bounds = getLocalBounds().toFloat();
    auto glowGradient = juce::ColourGradient(
        juce::Colour(0xff8b5cf6).withAlpha(0.08f), bounds.getCentreX(), 0.0f,
        juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getHeight() * 0.5f,
        false);

    g.setGradientFill(glowGradient);
    g.fillRect(bounds);
}

void HistoryPanel::resized()
{
    auto bounds = getLocalBounds().reduced(15);

    auto topRow = bounds.removeFromTop(35);
    searchBox.setBounds(topRow.removeFromLeft(topRow.getWidth() - 200));
    topRow.removeFromLeft(10);
    filterComboBox.setBounds(topRow.removeFromLeft(100));
    topRow.removeFromLeft(10);
    clearButton.setBounds(topRow);

    bounds.removeFromTop(10);
    historyList.setBounds(bounds);
}

void HistoryPanel::refreshList()
{
    updateList();
}

void HistoryPanel::setFilter(HistoryItemType type)
{
    currentFilter = type;
    updateList();
}

void HistoryPanel::clearFilter()
{
    currentFilter.reset();
    updateList();
}

void HistoryPanel::textEditorTextChanged(juce::TextEditor& editor)
{
    juce::ignoreUnused(editor);
    updateList();
}

void HistoryPanel::updateList()
{
    auto query = searchBox.getText();
    std::vector<HistoryItem> filteredItems;

    if (query.isNotEmpty())
    {
        filteredItems = historyManager.search(query);
    }
    else if (currentFilter.has_value())
    {
        filteredItems = historyManager.getItemsByType(*currentFilter);
    }
    else
    {
        filteredItems = historyManager.getAllItems();
    }

    if (currentFilter.has_value() && query.isNotEmpty())
    {
        std::vector<HistoryItem> doubleFiltered;
        for (const auto& item : filteredItems)
        {
            if (item.type == *currentFilter)
                doubleFiltered.push_back(item);
        }
        filteredItems = doubleFiltered;
    }

    listModel.setItems(filteredItems);
    historyList.updateContent();
    historyList.repaint();
}

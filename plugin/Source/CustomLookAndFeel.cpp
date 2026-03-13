#include "CustomLookAndFeel.h"

CustomLookAndFeel::CustomLookAndFeel()
{
    primaryColour = juce::Colour(0xff6366f1);
    secondaryColour = juce::Colour(0xff8b5cf6);
    accentColour = juce::Colour(0xff22d3ee);
    backgroundColour = juce::Colour(0xff0f0f1a);
    surfaceColour = juce::Colour(0xff1a1a2e);
    textColour = juce::Colour(0xfff8fafc);
    dimTextColour = juce::Colour(0xff94a3b8);

    setColour(juce::ResizableWindow::backgroundColourId, backgroundColour);
    setColour(juce::TextButton::buttonColourId, primaryColour);
    setColour(juce::TextButton::textColourOffId, textColour);
    setColour(juce::Label::textColourId, textColour);
    setColour(juce::Slider::thumbColourId, accentColour);
    setColour(juce::Slider::trackColourId, surfaceColour);
    setColour(juce::TabbedComponent::backgroundColourId, backgroundColour);
    setColour(juce::TabbedButtonBar::tabTextColourId, dimTextColour);
    setColour(juce::TabbedButtonBar::frontTextColourId, textColour);
    setColour(juce::ListBox::backgroundColourId, surfaceColour);
    setColour(juce::ToggleButton::textColourId, textColour);
    setColour(juce::ToggleButton::tickColourId, accentColour);
}

void CustomLookAndFeel::drawGlassEffect(juce::Graphics& g, juce::Rectangle<float> bounds, float cornerSize)
{
    auto gradient = juce::ColourGradient(
        juce::Colours::white.withAlpha(0.1f), bounds.getX(), bounds.getY(),
        juce::Colours::white.withAlpha(0.02f), bounds.getX(), bounds.getBottom(),
        false);

    g.setGradientFill(gradient);
    g.fillRoundedRectangle(bounds.reduced(0, bounds.getHeight() * 0.5f).withHeight(bounds.getHeight() * 0.5f), cornerSize);
}

void CustomLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& buttonBackgroundColour,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto cornerSize = 8.0f;

    juce::Colour baseColour = buttonBackgroundColour;
    if (shouldDrawButtonAsDown)
        baseColour = baseColour.darker(0.2f);
    else if (shouldDrawButtonAsHighlighted)
        baseColour = baseColour.brighter(0.1f);

    auto gradient = juce::ColourGradient(
        baseColour.brighter(0.1f), bounds.getX(), bounds.getY(),
        baseColour.darker(0.1f), bounds.getX(), bounds.getBottom(),
        false);

    g.setGradientFill(gradient);
    g.fillRoundedRectangle(bounds, cornerSize);

    if (!shouldDrawButtonAsDown)
        drawGlassEffect(g, bounds, cornerSize);

    g.setColour(baseColour.brighter(0.3f).withAlpha(0.5f));
    g.drawRoundedRectangle(bounds, cornerSize, 1.0f);

    if (shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown)
    {
        g.setColour(accentColour.withAlpha(0.3f));
        g.drawRoundedRectangle(bounds.expanded(2.0f), cornerSize + 2.0f, 2.0f);
    }
}

void CustomLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted);

    auto font = juce::Font(14.0f, juce::Font::bold);
    g.setFont(font);

    auto textColourToUse = button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId
                                                                     : juce::TextButton::textColourOffId);

    if (shouldDrawButtonAsDown)
        textColourToUse = textColourToUse.withAlpha(0.8f);

    g.setColour(textColourToUse);

    auto bounds = button.getLocalBounds().reduced(4);

    if (shouldDrawButtonAsDown)
        bounds.translate(0, 1);

    g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
}

void CustomLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos, float minSliderPos, float maxSliderPos,
                                          juce::Slider::SliderStyle style,
                                          juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos);

    auto isVertical = style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical;

    if (isVertical)
    {
        auto trackWidth = 8.0f;
        auto trackX = static_cast<float>(x) + (static_cast<float>(width) - trackWidth) * 0.5f;
        auto trackBounds = juce::Rectangle<float>(trackX, static_cast<float>(y),
                                                   trackWidth, static_cast<float>(height));

        g.setColour(surfaceColour.darker(0.3f));
        g.fillRoundedRectangle(trackBounds, trackWidth * 0.5f);

        g.setColour(surfaceColour.brighter(0.1f));
        g.drawRoundedRectangle(trackBounds, trackWidth * 0.5f, 1.0f);

        auto fillHeight = static_cast<float>(y) + static_cast<float>(height) - sliderPos;
        if (fillHeight > 0)
        {
            auto fillBounds = juce::Rectangle<float>(trackX, sliderPos, trackWidth, fillHeight);

            auto gradient = juce::ColourGradient(
                accentColour, fillBounds.getX(), fillBounds.getBottom(),
                primaryColour, fillBounds.getX(), fillBounds.getY(),
                false);

            g.setGradientFill(gradient);
            g.fillRoundedRectangle(fillBounds, trackWidth * 0.5f);

            g.setColour(juce::Colours::white.withAlpha(0.15f));
            g.fillRoundedRectangle(fillBounds.withWidth(trackWidth * 0.4f).withX(trackX + trackWidth * 0.1f), trackWidth * 0.2f);
        }

        auto thumbWidth = 24.0f;
        auto thumbHeight = 12.0f;
        auto thumbX = static_cast<float>(x) + (static_cast<float>(width) - thumbWidth) * 0.5f;
        auto thumbY = sliderPos - thumbHeight * 0.5f;
        auto thumbBounds = juce::Rectangle<float>(thumbX, thumbY, thumbWidth, thumbHeight);

        auto thumbGradient = juce::ColourGradient(
            surfaceColour.brighter(0.4f), thumbBounds.getX(), thumbBounds.getY(),
            surfaceColour.brighter(0.1f), thumbBounds.getX(), thumbBounds.getBottom(),
            false);

        g.setGradientFill(thumbGradient);
        g.fillRoundedRectangle(thumbBounds, 4.0f);

        g.setColour(accentColour.withAlpha(0.8f));
        g.drawRoundedRectangle(thumbBounds, 4.0f, 1.5f);

        g.setColour(textColour.withAlpha(0.5f));
        g.fillRoundedRectangle(thumbBounds.reduced(thumbWidth * 0.3f, 3.0f), 1.0f);
    }
    else
    {
        auto trackBounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height));
        auto cornerSize = static_cast<float>(height) / 2.0f;

        g.setColour(surfaceColour);
        g.fillRoundedRectangle(trackBounds, cornerSize);

        g.setColour(surfaceColour.brighter(0.2f));
        g.drawRoundedRectangle(trackBounds, cornerSize, 1.0f);

        auto fillWidth = sliderPos - static_cast<float>(x);
        if (fillWidth > 0)
        {
            auto fillBounds = trackBounds.withWidth(fillWidth);

            auto gradient = juce::ColourGradient(
                primaryColour, fillBounds.getX(), fillBounds.getY(),
                secondaryColour, fillBounds.getRight(), fillBounds.getY(),
                false);

            g.setGradientFill(gradient);
            g.fillRoundedRectangle(fillBounds, cornerSize);

            g.setColour(juce::Colours::white.withAlpha(0.3f));
            g.fillRoundedRectangle(fillBounds.reduced(0, fillBounds.getHeight() * 0.5f), cornerSize);
        }
    }

    if (!slider.isEnabled())
    {
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillRect(x, y, width, height);
    }
}

void CustomLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    juce::ignoreUnused(slider);

    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(8.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centreX = bounds.getCentreX();
    auto centreY = bounds.getCentreY();
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(surfaceColour);
    g.fillEllipse(rx, ry, rw, rw);

    g.setColour(surfaceColour.brighter(0.3f));
    g.drawEllipse(rx, ry, rw, rw, 2.0f);

    juce::Path arcPath;
    arcPath.addCentredArc(centreX, centreY, radius - 4.0f, radius - 4.0f,
                          0.0f, rotaryStartAngle, angle, true);

    auto gradient = juce::ColourGradient(
        primaryColour, centreX, ry,
        accentColour, centreX, ry + rw,
        false);

    g.setGradientFill(gradient);
    g.strokePath(arcPath, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointerPath;
    auto pointerLength = radius * 0.6f;
    auto pointerThickness = 3.0f;
    pointerPath.addRoundedRectangle(-pointerThickness * 0.5f, -radius + 6.0f, pointerThickness, pointerLength, 1.5f);
    pointerPath.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    g.setColour(textColour);
    g.fillPath(pointerPath);
}

void CustomLookAndFeel::drawTabButton(juce::TabBarButton& button,
                                       juce::Graphics& g,
                                       bool isMouseOver,
                                       bool isMouseDown)
{
    auto bounds = button.getLocalBounds().toFloat();
    auto isFrontTab = button.isFrontTab();

    g.setColour(backgroundColour);
    g.fillRect(bounds);

    if (isFrontTab)
    {
        auto tabBounds = bounds.reduced(4.0f, 4.0f).withTrimmedBottom(0.0f);
        auto gradient = juce::ColourGradient(
            surfaceColour.brighter(0.15f), tabBounds.getX(), tabBounds.getY(),
            surfaceColour, tabBounds.getX(), tabBounds.getBottom(),
            false);
        g.setGradientFill(gradient);
        g.fillRoundedRectangle(tabBounds, 8.0f);

        g.setColour(accentColour);
        g.fillRoundedRectangle(tabBounds.getX() + 8.0f, tabBounds.getBottom() - 3.0f, tabBounds.getWidth() - 16.0f, 3.0f, 1.5f);
    }
    else
    {
        if (isMouseOver || isMouseDown)
        {
            g.setColour(surfaceColour.withAlpha(0.6f));
            g.fillRoundedRectangle(bounds.reduced(6.0f, 6.0f), 6.0f);
        }
    }

    g.setColour(isFrontTab ? textColour : dimTextColour);
    g.setFont(juce::Font(14.0f, isFrontTab ? juce::Font::bold : juce::Font::plain));
    g.drawText(button.getButtonText(), bounds, juce::Justification::centred, false);
}

void CustomLookAndFeel::drawTabAreaBehindFrontButton(juce::TabbedButtonBar& bar,
                                                      juce::Graphics& g,
                                                      int w, int h)
{
    juce::ignoreUnused(bar, w, h, g);
}

void CustomLookAndFeel::drawProgressBar(juce::Graphics& g,
                                         juce::ProgressBar& progressBar,
                                         int width, int height,
                                         double progress,
                                         const juce::String& textToShow)
{
    auto bounds = juce::Rectangle<float>(0, 0, static_cast<float>(width), static_cast<float>(height));
    auto cornerSize = static_cast<float>(height) / 2.0f;

    g.setColour(surfaceColour);
    g.fillRoundedRectangle(bounds, cornerSize);

    g.setColour(surfaceColour.brighter(0.2f));
    g.drawRoundedRectangle(bounds, cornerSize, 1.0f);

    if (progress >= 0.0 && progress <= 1.0)
    {
        auto fillBounds = bounds.withWidth(bounds.getWidth() * static_cast<float>(progress));

        if (fillBounds.getWidth() > 0)
        {
            auto gradient = juce::ColourGradient(
                primaryColour, fillBounds.getX(), fillBounds.getY(),
                accentColour, fillBounds.getRight(), fillBounds.getY(),
                false);

            g.setGradientFill(gradient);
            g.fillRoundedRectangle(fillBounds, cornerSize);

            g.setColour(juce::Colours::white.withAlpha(0.2f));
            g.fillRoundedRectangle(fillBounds.reduced(0, fillBounds.getHeight() * 0.5f), cornerSize);
        }
    }

    if (textToShow.isNotEmpty())
    {
        g.setColour(textColour);
        g.setFont(juce::Font(12.0f, juce::Font::bold));
        g.drawText(textToShow, bounds, juce::Justification::centred, false);
    }

    juce::ignoreUnused(progressBar);
}

void CustomLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.fillAll(label.findColour(juce::Label::backgroundColourId));

    if (!label.isBeingEdited())
    {
        auto textColourToUse = label.findColour(juce::Label::textColourId);
        auto bounds = label.getLocalBounds().toFloat();

        g.setColour(textColourToUse);
        g.setFont(label.getFont());
        g.drawText(label.getText(), bounds, label.getJustificationType(), true);
    }
}

void CustomLookAndFeel::drawToggleButton(juce::Graphics& g,
                                          juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsDown);

    auto bounds = button.getLocalBounds().toFloat();
    auto tickBounds = bounds.removeFromLeft(bounds.getHeight()).reduced(4.0f);

    g.setColour(surfaceColour);
    g.fillRoundedRectangle(tickBounds, 4.0f);

    g.setColour(surfaceColour.brighter(0.3f));
    g.drawRoundedRectangle(tickBounds, 4.0f, 1.0f);

    if (button.getToggleState())
    {
        auto gradient = juce::ColourGradient(
            primaryColour, tickBounds.getX(), tickBounds.getY(),
            accentColour, tickBounds.getRight(), tickBounds.getBottom(),
            false);

        g.setGradientFill(gradient);
        g.fillRoundedRectangle(tickBounds.reduced(2.0f), 3.0f);

        g.setColour(textColour);
        auto tick = tickBounds.reduced(5.0f);
        juce::Path checkPath;
        checkPath.startNewSubPath(tick.getX(), tick.getCentreY());
        checkPath.lineTo(tick.getX() + tick.getWidth() * 0.35f, tick.getBottom() - 2.0f);
        checkPath.lineTo(tick.getRight(), tick.getY() + 2.0f);
        g.strokePath(checkPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour(accentColour.withAlpha(0.2f));
        g.drawRoundedRectangle(tickBounds.expanded(2.0f), 5.0f, 2.0f);
    }

    g.setColour(button.findColour(juce::ToggleButton::textColourId));
    g.setFont(juce::Font(13.0f));
    g.drawText(button.getButtonText(), bounds.reduced(4.0f, 0), juce::Justification::centredLeft, true);
}

void CustomLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int buttonX, int buttonY, int buttonW, int buttonH,
                                      juce::ComboBox& box)
{
    juce::ignoreUnused(buttonX, buttonY, buttonW, buttonH);

    auto bounds = juce::Rectangle<float>(0, 0, static_cast<float>(width), static_cast<float>(height));
    auto cornerSize = 8.0f;

    auto baseColour = surfaceColour;
    if (isButtonDown)
        baseColour = baseColour.brighter(0.1f);
    else if (box.isMouseOver())
        baseColour = baseColour.brighter(0.05f);

    auto gradient = juce::ColourGradient(
        baseColour.brighter(0.1f), bounds.getX(), bounds.getY(),
        baseColour.darker(0.05f), bounds.getX(), bounds.getBottom(),
        false);

    g.setGradientFill(gradient);
    g.fillRoundedRectangle(bounds, cornerSize);

    g.setColour(surfaceColour.brighter(0.3f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), cornerSize, 1.0f);

    if (box.isMouseOver() && !isButtonDown)
    {
        g.setColour(accentColour.withAlpha(0.3f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), cornerSize, 1.5f);
    }

    auto arrowZone = juce::Rectangle<float>(static_cast<float>(width) - 25.0f, 0.0f, 20.0f, static_cast<float>(height));
    juce::Path arrow;
    auto arrowSize = 6.0f;
    auto arrowX = arrowZone.getCentreX();
    auto arrowY = arrowZone.getCentreY();

    arrow.addTriangle(arrowX - arrowSize, arrowY - arrowSize * 0.5f,
                      arrowX + arrowSize, arrowY - arrowSize * 0.5f,
                      arrowX, arrowY + arrowSize * 0.5f);

    g.setColour(box.isEnabled() ? accentColour : dimTextColour);
    g.fillPath(arrow);
}

void CustomLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    auto bounds = juce::Rectangle<float>(0, 0, static_cast<float>(width), static_cast<float>(height));

    g.setColour(surfaceColour.darker(0.2f));
    g.fillRoundedRectangle(bounds, 8.0f);

    g.setColour(surfaceColour.brighter(0.2f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);
}

void CustomLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                           bool isSeparator, bool isActive, bool isHighlighted,
                                           bool isTicked, bool hasSubMenu,
                                           const juce::String& text, const juce::String& shortcutKeyText,
                                           const juce::Drawable* icon, const juce::Colour* textColourPtr)
{
    juce::ignoreUnused(shortcutKeyText, icon, textColourPtr, hasSubMenu);

    if (isSeparator)
    {
        auto separatorArea = area.reduced(5, 0).withHeight(1).withCentre(area.getCentre());
        g.setColour(surfaceColour.brighter(0.2f));
        g.fillRect(separatorArea);
        return;
    }

    auto bounds = area.toFloat().reduced(4.0f, 2.0f);

    if (isHighlighted && isActive)
    {
        auto gradient = juce::ColourGradient(
            primaryColour.withAlpha(0.3f), bounds.getX(), bounds.getY(),
            secondaryColour.withAlpha(0.2f), bounds.getRight(), bounds.getY(),
            false);
        g.setGradientFill(gradient);
        g.fillRoundedRectangle(bounds, 6.0f);
    }

    auto textBounds = area.reduced(12, 0);

    if (isTicked)
    {
        auto tickBounds = textBounds.removeFromLeft(20).toFloat().reduced(2.0f);
        g.setColour(accentColour);
        juce::Path checkPath;
        checkPath.startNewSubPath(tickBounds.getX() + 2, tickBounds.getCentreY());
        checkPath.lineTo(tickBounds.getCentreX(), tickBounds.getBottom() - 4);
        checkPath.lineTo(tickBounds.getRight() - 2, tickBounds.getY() + 4);
        g.strokePath(checkPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour(isActive ? textColour : dimTextColour);
    g.setFont(juce::Font(14.0f));
    g.drawText(text, textBounds, juce::Justification::centredLeft, true);
}

juce::Font CustomLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    juce::ignoreUnused(box);
    return juce::Font(14.0f);
}

juce::Font CustomLookAndFeel::getPopupMenuFont()
{
    return juce::Font(14.0f);
}

void CustomLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(10, 0, box.getWidth() - 30, box.getHeight());
    label.setFont(getComboBoxFont(box));
    label.setColour(juce::Label::textColourId, textColour);
}

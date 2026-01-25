#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel();
    ~CustomLookAndFeel() override = default;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawTabButton(juce::TabBarButton& button,
                       juce::Graphics& g,
                       bool isMouseOver,
                       bool isMouseDown) override;

    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar& bar,
                                      juce::Graphics& g,
                                      int w, int h) override;

    void drawProgressBar(juce::Graphics& g,
                         juce::ProgressBar& progressBar,
                         int width, int height,
                         double progress,
                         const juce::String& textToShow) override;

    void drawLabel(juce::Graphics& g, juce::Label& label) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    juce::Colour primaryColour;
    juce::Colour secondaryColour;
    juce::Colour accentColour;
    juce::Colour backgroundColour;
    juce::Colour surfaceColour;
    juce::Colour textColour;
    juce::Colour dimTextColour;

private:
    void drawGlassEffect(juce::Graphics& g, juce::Rectangle<float> bounds, float cornerSize);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CustomLookAndFeel)
};

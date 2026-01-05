#include "OrganicLookAndFeel.h"

OrganicLookAndFeel::OrganicLookAndFeel()
{
    // Set colors for UA-style light metal theme
    setColour(juce::Slider::backgroundColourId, UIHelpers::Colors::panelDark);
    setColour(juce::Slider::thumbColourId, UIHelpers::Colors::metalLight);
    setColour(juce::Slider::trackColourId, UIHelpers::Colors::metalMid);
    setColour(juce::Slider::rotarySliderFillColourId, UIHelpers::Colors::metalLight);
    setColour(juce::Slider::rotarySliderOutlineColourId, UIHelpers::Colors::metalDark);

    // Labels - white text for dark panels (where knobs are)
    setColour(juce::Label::textColourId, UIHelpers::Colors::textWhite);
    setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);

    setColour(juce::TextButton::buttonColourId, UIHelpers::Colors::metalMid);
    setColour(juce::TextButton::buttonOnColourId, UIHelpers::Colors::accentRed);
    setColour(juce::TextButton::textColourOffId, UIHelpers::Colors::textBright);
    setColour(juce::TextButton::textColourOnId, UIHelpers::Colors::textWhite);

    setColour(juce::ToggleButton::textColourId, UIHelpers::Colors::textWhite);
    setColour(juce::ToggleButton::tickColourId, UIHelpers::Colors::meterGreen);
    setColour(juce::ToggleButton::tickDisabledColourId, UIHelpers::Colors::textDim);

    setColour(juce::ComboBox::backgroundColourId, UIHelpers::Colors::panelDark);
    setColour(juce::ComboBox::textColourId, UIHelpers::Colors::textWhite);
    setColour(juce::ComboBox::outlineColourId, UIHelpers::Colors::metalDark);
    setColour(juce::ComboBox::arrowColourId, UIHelpers::Colors::textWhite);

    setColour(juce::PopupMenu::backgroundColourId, UIHelpers::Colors::panelDark);
    setColour(juce::PopupMenu::textColourId, UIHelpers::Colors::textWhite);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, UIHelpers::Colors::accentBlue.withAlpha(0.3f));
    setColour(juce::PopupMenu::highlightedTextColourId, UIHelpers::Colors::textWhite);
}

OrganicLookAndFeel::~OrganicLookAndFeel()
{
}

void OrganicLookAndFeel::updateAnimationPhase(float deltaTime)
{
    animationPhase += deltaTime * animationSpeed;
    if (animationPhase > juce::MathConstants<float>::twoPi * 1000.0f)
        animationPhase -= juce::MathConstants<float>::twoPi * 1000.0f;
}

//==============================================================================
// Premium Rotary Slider Drawing
//==============================================================================

void OrganicLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPosProportional,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const float radius = (float)juce::jmin(width / 2, height / 2) - 8.0f;
    const float centreX = (float)x + (float)width * 0.5f;
    const float centreY = (float)y + (float)height * 0.5f;

    const float rx = centreX - radius;
    const float ry = centreY - radius;
    const float rw = radius * 2.0f;

    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const bool isEnabled = slider.isEnabled();
    const bool isHovered = slider.isMouseOver();
    const bool isDragging = slider.isMouseButtonDown();

    juce::ignoreUnused(isEnabled);

    juce::Rectangle<float> knobBounds(rx, ry, rw, rw);

    // Draw silver metal 3D knob (UA style - no value arc, just the knob)
    UIHelpers::drawKnobCap(g, knobBounds, angle, isHovered, isDragging);
}

void OrganicLookAndFeel::drawKnobBody(juce::Graphics& g,
                                       juce::Rectangle<float> bounds,
                                       float irregularity,
                                       float phase,
                                       bool isEnabled,
                                       bool isHovered)
{
    // Legacy - now using drawKnobCap from UIHelpers
    juce::ignoreUnused(irregularity, phase);
    UIHelpers::drawKnobCap(g, bounds, 0.0f, isHovered, false);
}

void OrganicLookAndFeel::drawKnobValueArc(juce::Graphics& g,
                                           juce::Rectangle<float> bounds,
                                           float startAngle,
                                           float endAngle,
                                           float valueAngle)
{
    float normalizedValue = (valueAngle - startAngle) / (endAngle - startAngle);
    UIHelpers::drawValueArc(g, bounds, normalizedValue, startAngle, endAngle,
                            UIHelpers::Colors::accentGold, 3.0f);
}

void OrganicLookAndFeel::drawKnobIndicator(juce::Graphics& g,
                                            juce::Rectangle<float> bounds,
                                            float angle)
{
    // Indicator is now drawn as part of drawKnobCap
    juce::ignoreUnused(g, bounds, angle);
}

void OrganicLookAndFeel::drawKnobGlow(juce::Graphics& g,
                                       juce::Rectangle<float> bounds,
                                       float intensity,
                                       juce::Colour colour)
{
    if (intensity <= 0.0f) return;
    UIHelpers::drawRadialGlow(g, bounds.getCentre(), bounds.getWidth() * 0.5f, colour, intensity);
}

//==============================================================================
// Linear Slider Drawing
//==============================================================================

void OrganicLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float minSliderPos,
                                           float maxSliderPos,
                                           juce::Slider::SliderStyle style,
                                           juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos);

    const bool isHorizontal = style == juce::Slider::LinearHorizontal ||
                              style == juce::Slider::LinearBar;

    const float trackHeight = isHorizontal ? 6.0f : (float)width * 0.2f;
    const float trackWidth = isHorizontal ? (float)width : 6.0f;

    juce::Rectangle<float> trackBounds;

    if (isHorizontal)
    {
        trackBounds = juce::Rectangle<float>(
            (float)x,
            (float)y + ((float)height - trackHeight) * 0.5f,
            trackWidth,
            trackHeight
        );
    }
    else
    {
        trackBounds = juce::Rectangle<float>(
            (float)x + ((float)width - trackWidth) * 0.5f,
            (float)y,
            trackWidth,
            (float)height
        );
    }

    // Draw inset track
    UIHelpers::drawInsetPanel(g, trackBounds, trackHeight * 0.5f, 1.0f);

    // Draw filled portion
    juce::Rectangle<float> filledBounds;

    if (isHorizontal)
    {
        filledBounds = trackBounds.withWidth(sliderPos - (float)x);
    }
    else
    {
        float fillHeight = (float)y + (float)height - sliderPos;
        filledBounds = trackBounds.withTop(sliderPos).withHeight(fillHeight);
    }

    if (filledBounds.getWidth() > 0 && filledBounds.getHeight() > 0)
    {
        juce::ColourGradient fillGradient(
            UIHelpers::Colors::accentGold.darker(0.1f),
            filledBounds.getTopLeft(),
            UIHelpers::Colors::accentGold.brighter(0.2f),
            filledBounds.getBottomRight(),
            false
        );
        g.setGradientFill(fillGradient);

        juce::Path trackPath;
        trackPath.addRoundedRectangle(trackBounds, trackHeight * 0.5f);
        g.saveState();
        g.reduceClipRegion(trackPath);
        g.fillRect(filledBounds);
        g.restoreState();
    }

    // Draw thumb knob
    const float thumbSize = 18.0f;
    juce::Rectangle<float> thumbBounds;

    if (isHorizontal)
    {
        thumbBounds = juce::Rectangle<float>(
            sliderPos - thumbSize * 0.5f,
            trackBounds.getCentreY() - thumbSize * 0.5f,
            thumbSize,
            thumbSize
        );
    }
    else
    {
        thumbBounds = juce::Rectangle<float>(
            trackBounds.getCentreX() - thumbSize * 0.5f,
            sliderPos - thumbSize * 0.5f,
            thumbSize,
            thumbSize
        );
    }

    // Draw thumb as mini knob
    UIHelpers::drawKnobCap(g, thumbBounds, 0.0f, slider.isMouseOver(), slider.isMouseButtonDown());
}

//==============================================================================
// Button Drawing
//==============================================================================

void OrganicLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                               juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(backgroundColour);

    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    float cornerSize = 6.0f;

    if (shouldDrawButtonAsDown)
    {
        UIHelpers::drawInsetPanel(g, bounds, cornerSize, 2.0f);
    }
    else
    {
        UIHelpers::drawRaisedPanel(g, bounds, cornerSize);
    }

    // Glow on toggle state
    if (button.getToggleState())
    {
        g.setColour(UIHelpers::Colors::accentGold.withAlpha(0.15f));
        g.fillRoundedRectangle(bounds.reduced(2), cornerSize - 1);

        // LED indicator
        auto ledBounds = juce::Rectangle<float>(bounds.getRight() - 14, bounds.getCentreY() - 4, 8, 8);
        UIHelpers::drawLED(g, ledBounds, true, UIHelpers::Colors::accentGold);
    }

    // Hover highlight
    if (shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown)
    {
        g.setColour(UIHelpers::Colors::highlightWhite);
        g.drawRoundedRectangle(bounds.reduced(1), cornerSize, 1.0f);
    }
}

void OrganicLookAndFeel::drawButtonText(juce::Graphics& g,
                                         juce::TextButton& button,
                                         bool shouldDrawButtonAsHighlighted,
                                         bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted);

    auto bounds = button.getLocalBounds();
    auto font = getTextButtonFont(button, button.getHeight());

    g.setFont(font);
    g.setColour(button.getToggleState()
        ? UIHelpers::Colors::textGold
        : (shouldDrawButtonAsDown ? UIHelpers::Colors::textBright : UIHelpers::Colors::textNormal));

    g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
}

void OrganicLookAndFeel::drawToggleButton(juce::Graphics& g,
                                           juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsDown);

    auto bounds = button.getLocalBounds().toFloat();
    float toggleSize = juce::jmin(20.0f, bounds.getHeight() - 4.0f);

    juce::Rectangle<float> toggleBounds(
        bounds.getX() + 4.0f,
        bounds.getCentreY() - toggleSize * 0.5f,
        toggleSize,
        toggleSize
    );

    // Draw LED-style toggle
    UIHelpers::drawLED(g, toggleBounds, button.getToggleState(), UIHelpers::Colors::accentGold);

    // Border highlight on hover
    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour(UIHelpers::Colors::accentGold.withAlpha(0.3f));
        g.drawEllipse(toggleBounds.expanded(1), 1.0f);
    }

    // Draw label text
    auto textBounds = bounds.withLeft(toggleBounds.getRight() + 10.0f);
    UIHelpers::drawLabel(g, textBounds, button.getButtonText(), 12.0f,
                         juce::Justification::centredLeft, button.getToggleState());
}

//==============================================================================
// ComboBox Drawing
//==============================================================================

void OrganicLookAndFeel::drawComboBox(juce::Graphics& g,
                                       int width, int height,
                                       bool isButtonDown,
                                       int buttonX, int buttonY,
                                       int buttonW, int buttonH,
                                       juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0, 0, (float)width, (float)height).reduced(1.0f);
    float cornerSize = 4.0f;

    // Draw inset panel
    UIHelpers::drawInsetPanel(g, bounds, cornerSize, 1.0f);

    // Arrow
    juce::Path arrowPath;
    float arrowX = (float)buttonX + (float)buttonW * 0.5f;
    float arrowY = (float)buttonY + (float)buttonH * 0.5f;
    float arrowSize = 4.0f;

    arrowPath.startNewSubPath(arrowX - arrowSize, arrowY - arrowSize * 0.4f);
    arrowPath.lineTo(arrowX, arrowY + arrowSize * 0.4f);
    arrowPath.lineTo(arrowX + arrowSize, arrowY - arrowSize * 0.4f);

    g.setColour(isButtonDown ? UIHelpers::Colors::accentGold : UIHelpers::Colors::textNormal);
    g.strokePath(arrowPath, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Hover highlight
    if (box.isMouseOver())
    {
        g.setColour(UIHelpers::Colors::accentGold.withAlpha(0.2f));
        g.drawRoundedRectangle(bounds, cornerSize, 1.0f);
    }
}

//==============================================================================
// Label Drawing
//==============================================================================

void OrganicLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.fillAll(label.findColour(juce::Label::backgroundColourId));

    if (!label.isBeingEdited())
    {
        const float alpha = label.isEnabled() ? 1.0f : 0.5f;
        const juce::Font font(getLabelFont(label));

        g.setColour(label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha));
        g.setFont(font);

        auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());

        g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
                         juce::jmax(1, (int)((float)textArea.getHeight() / font.getHeight())),
                         label.getMinimumHorizontalScale());
    }
}

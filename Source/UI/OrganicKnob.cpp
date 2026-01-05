#include "OrganicKnob.h"

OrganicKnob::OrganicKnob()
    : OrganicKnob("")
{
}

OrganicKnob::OrganicKnob(const juce::String& name)
    : juce::Slider(name)
{
    setSliderStyle(juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                        juce::MathConstants<float>::pi * 2.75f,
                        true);

    // Start animation timer for breathing effect
    if (breathingEnabled)
    {
        startAnimation();
    }
}

OrganicKnob::~OrganicKnob()
{
    stopTimer();
}

//==============================================================================
// Component Overrides
//==============================================================================

void OrganicKnob::paint(juce::Graphics& g)
{
    // Let the LookAndFeel draw the rotary slider
    auto& lf = getLookAndFeel();

    auto sliderBounds = getLocalBounds();

    // Reserve space for label at bottom if we have one
    int labelHeight = label.isNotEmpty() ? 20 : 0;
    int valueLabelHeight = showValueOnHover ? 18 : 0;

    auto knobBounds = sliderBounds.reduced(4);
    if (labelHeight > 0)
        knobBounds.removeFromBottom(labelHeight);

    // Draw the rotary slider
    float sliderPos = (float)(getValue() - getMinimum()) / (float)(getMaximum() - getMinimum());

    lf.drawRotarySlider(g,
                        knobBounds.getX(),
                        knobBounds.getY(),
                        knobBounds.getWidth(),
                        knobBounds.getHeight(),
                        sliderPos,
                        getRotaryParameters().startAngleRadians,
                        getRotaryParameters().endAngleRadians,
                        *this);

    // Draw value label on hover
    if (showValueOnHover && valueLabelOpacity > 0.01f)
    {
        g.setColour(UIHelpers::Colors::textBright.withAlpha(valueLabelOpacity));
        g.setFont(juce::Font(14.0f).boldened());

        juce::Rectangle<int> valueBounds(
            knobBounds.getCentreX() - 40,
            knobBounds.getCentreY() - 9,
            80,
            valueLabelHeight
        );

        g.drawText(getFormattedValue(), valueBounds, juce::Justification::centred, false);
    }

    // Draw label below knob
    if (label.isNotEmpty())
    {
        g.setColour(UIHelpers::Colors::textDim);
        g.setFont(juce::Font(12.0f));

        juce::Rectangle<int> labelBounds = sliderBounds;
        labelBounds = labelBounds.removeFromBottom(labelHeight);

        g.drawText(label, labelBounds, juce::Justification::centredTop, false);
    }

    // Draw subtle glow pulse when value changes
    if (valuePulseAmount > 0.01f)
    {
        float glowRadius = knobBounds.getWidth() * 0.4f * valuePulseAmount;
        UIHelpers::drawRadialGlow(g,
                                  knobBounds.getCentre().toFloat(),
                                  glowRadius,
                                  UIHelpers::Colors::accentCyan,
                                  valuePulseAmount * 0.4f);
    }
}

void OrganicKnob::resized()
{
    juce::Slider::resized();
}

void OrganicKnob::mouseEnter(const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter(event);
    targetHoverAmount = 1.0f;
    startAnimation();
}

void OrganicKnob::mouseExit(const juce::MouseEvent& event)
{
    juce::Slider::mouseExit(event);
    targetHoverAmount = 0.0f;
    startAnimation();
}

void OrganicKnob::valueChanged()
{
    juce::Slider::valueChanged();

    // Trigger value pulse animation
    valuePulseAmount = 1.0f;
    startAnimation();
}

//==============================================================================
// Timer Callback
//==============================================================================

void OrganicKnob::timerCallback()
{
    juce::uint32 currentTime = juce::Time::getMillisecondCounter();
    float deltaTime = (lastAnimationTime == 0)
        ? (1.0f / animationFps)
        : (float)(currentTime - lastAnimationTime) / 1000.0f;

    // Clamp delta to avoid jumps after long pauses
    deltaTime = juce::jmin(deltaTime, 0.1f);
    lastAnimationTime = currentTime;

    updateAnimationState(deltaTime);

    // Check if we need to continue animating
    bool needsAnimation = breathingEnabled ||
                          std::abs(hoverAmount - targetHoverAmount) > 0.001f ||
                          valuePulseAmount > 0.001f ||
                          (showValueOnHover && std::abs(valueLabelOpacity - targetHoverAmount) > 0.001f);

    if (needsAnimation)
    {
        repaint();
    }
    else
    {
        stopAnimationIfPossible();
    }
}

//==============================================================================
// Animation Management
//==============================================================================

void OrganicKnob::startAnimation()
{
    if (!animating)
    {
        animating = true;
        lastAnimationTime = juce::Time::getMillisecondCounter();
        startTimerHz((int)animationFps);
    }
}

void OrganicKnob::stopAnimationIfPossible()
{
    // Keep animating if breathing is enabled
    if (breathingEnabled)
        return;

    // Check if any animation is in progress
    if (std::abs(hoverAmount - targetHoverAmount) > 0.001f)
        return;

    if (valuePulseAmount > 0.001f)
        return;

    if (showValueOnHover && std::abs(valueLabelOpacity - targetHoverAmount) > 0.001f)
        return;

    animating = false;
    stopTimer();
}

void OrganicKnob::updateAnimationState(float deltaTime)
{
    // Update hover amount with smooth interpolation
    if (hoverAmount != targetHoverAmount)
    {
        float diff = targetHoverAmount - hoverAmount;
        float change = diff * hoverTransitionSpeed * deltaTime;

        // Snap to target if very close
        if (std::abs(diff) < 0.01f)
            hoverAmount = targetHoverAmount;
        else
            hoverAmount += change;

        hoverAmount = juce::jlimit(0.0f, 1.0f, hoverAmount);
    }

    // Update value pulse (decay)
    if (valuePulseAmount > 0.0f)
    {
        valuePulseAmount -= valuePulseDecay * deltaTime;
        valuePulseAmount = juce::jmax(0.0f, valuePulseAmount);
    }

    // Update breathing phase
    if (breathingEnabled)
    {
        breathingPhase += breathingSpeed * deltaTime;
        if (breathingPhase > juce::MathConstants<float>::twoPi)
            breathingPhase -= juce::MathConstants<float>::twoPi;
    }

    // Update value label opacity
    if (showValueOnHover)
    {
        float targetOpacity = targetHoverAmount;
        float diff = targetOpacity - valueLabelOpacity;
        float change = diff * labelFadeSpeed * deltaTime;

        if (std::abs(diff) < 0.01f)
            valueLabelOpacity = targetOpacity;
        else
            valueLabelOpacity += change;

        valueLabelOpacity = juce::jlimit(0.0f, 1.0f, valueLabelOpacity);
    }
}

//==============================================================================
// Value Display
//==============================================================================

juce::String OrganicKnob::getFormattedValue() const
{
    double value = getValue();

    // Use custom formatter if provided
    if (valueFormatter)
    {
        return valueFormatter(value);
    }

    // Default formatting
    juce::String result;

    if (decimalPlaces == 0)
    {
        result = juce::String((int)std::round(value));
    }
    else
    {
        result = juce::String(value, decimalPlaces);
    }

    if (valueSuffix.isNotEmpty())
    {
        result += " " + valueSuffix;
    }

    return result;
}

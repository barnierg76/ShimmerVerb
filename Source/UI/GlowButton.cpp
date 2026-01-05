#include "GlowButton.h"

GlowButton::GlowButton()
    : GlowButton("")
{
}

GlowButton::GlowButton(const juce::String& buttonName)
    : juce::Button(buttonName)
{
    setClickingTogglesState(true);
}

GlowButton::~GlowButton()
{
    stopTimer();
}

//==============================================================================
// Button Paint
//==============================================================================

void GlowButton::paintButton(juce::Graphics& g,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    float cornerRadius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.2f;

    // Calculate effective glow based on state and animations
    float effectiveGlow = glowAmount * glowIntensity;
    if (pulsingEnabled && getToggleState())
    {
        // Add breathing pulse
        float breathe = 0.7f + 0.3f * UIHelpers::breathe(pulsePhase, 1.0f);
        effectiveGlow *= breathe;
    }

    // Draw glow behind the button
    if (effectiveGlow > 0.01f)
    {
        float glowRadius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * glowRadiusFactor;
        UIHelpers::drawRadialGlow(g, bounds.getCentre(), glowRadius, glowColour, effectiveGlow);
    }

    // Create organic button shape
    juce::Path buttonPath;
    if (irregularity > 0.01f)
    {
        buttonPath = UIHelpers::createBlobPath(bounds, irregularity, blobPhase, 20);
    }
    else
    {
        buttonPath.addRoundedRectangle(bounds, cornerRadius);
    }

    // Draw shadow
    juce::DropShadow shadow(UIHelpers::Colors::shadowDark, 6, {0, 2});
    shadow.drawForPath(g, buttonPath);

    // Calculate button color based on state
    juce::Colour buttonColour = backgroundColour;

    if (getToggleState())
    {
        buttonColour = glowColour.darker(0.3f);
    }

    if (shouldDrawButtonAsDown || pressAmount > 0.01f)
    {
        float pressEffect = shouldDrawButtonAsDown ? 1.0f : pressAmount;
        buttonColour = buttonColour.darker(0.15f * pressEffect);
    }

    if (shouldDrawButtonAsHighlighted || hoverAmount > 0.01f)
    {
        float hoverEffect = shouldDrawButtonAsHighlighted ? 0.5f : hoverAmount * 0.5f;
        buttonColour = buttonColour.brighter(0.1f * hoverEffect);
    }

    // Draw button fill with gradient
    juce::ColourGradient fillGradient(
        buttonColour.brighter(0.08f),
        bounds.getTopLeft(),
        buttonColour,
        bounds.getBottomRight(),
        false
    );
    g.setGradientFill(fillGradient);
    g.fillPath(buttonPath);

    // Draw inner highlight when on
    if (getToggleState())
    {
        g.setColour(glowColour.withAlpha(0.15f));
        g.strokePath(buttonPath, juce::PathStrokeType(2.0f));
    }

    // Draw border
    float borderAlpha = getToggleState() ? 0.5f : 0.2f;
    borderAlpha += hoverAmount * 0.3f;
    g.setColour(glowColour.withAlpha(borderAlpha));
    g.strokePath(buttonPath, juce::PathStrokeType(1.0f));

    // Draw text
    if (getButtonText().isNotEmpty())
    {
        float textAlpha = isEnabled() ? 1.0f : 0.5f;
        g.setColour(textColour.withAlpha(textAlpha));
        g.setFont(juce::Font(14.0f));

        // Slight text offset when pressed
        auto textBounds = bounds;
        if (shouldDrawButtonAsDown)
        {
            textBounds = textBounds.translated(0.0f, 1.0f);
        }

        g.drawText(getButtonText(), textBounds.toNearestInt(),
                   juce::Justification::centred, true);
    }
}

//==============================================================================
// Mouse Handling
//==============================================================================

void GlowButton::mouseDown(const juce::MouseEvent& event)
{
    juce::Button::mouseDown(event);
    pressAmount = 1.0f;
    startAnimation();
}

void GlowButton::mouseUp(const juce::MouseEvent& event)
{
    juce::Button::mouseUp(event);

    // Handle momentary style
    if (style == Style::Momentary && getToggleState())
    {
        setToggleState(false, juce::sendNotificationSync);
    }

    startAnimation();
}

void GlowButton::mouseEnter(const juce::MouseEvent& event)
{
    juce::Button::mouseEnter(event);
    targetHoverAmount = 1.0f;
    startAnimation();
}

void GlowButton::mouseExit(const juce::MouseEvent& event)
{
    juce::Button::mouseExit(event);
    targetHoverAmount = 0.0f;
    startAnimation();
}

void GlowButton::clicked()
{
    // Update target glow amount based on new toggle state
    targetGlowAmount = getToggleState() ? 1.0f : 0.0f;
    startAnimation();
}

void GlowButton::enablementChanged()
{
    juce::Button::enablementChanged();
    repaint();
}

//==============================================================================
// Timer Callback
//==============================================================================

void GlowButton::timerCallback()
{
    juce::uint32 currentTime = juce::Time::getMillisecondCounter();
    float deltaTime = (lastAnimationTime == 0)
        ? (1.0f / animationFps)
        : (float)(currentTime - lastAnimationTime) / 1000.0f;

    // Clamp delta to avoid jumps
    deltaTime = juce::jmin(deltaTime, 0.1f);
    lastAnimationTime = currentTime;

    updateAnimationState(deltaTime);

    // Check if we need to continue animating
    bool needsAnimation = (pulsingEnabled && getToggleState()) ||
                          std::abs(glowAmount - targetGlowAmount) > 0.001f ||
                          std::abs(hoverAmount - targetHoverAmount) > 0.001f ||
                          pressAmount > 0.001f;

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

void GlowButton::startAnimation()
{
    if (!animating)
    {
        animating = true;
        lastAnimationTime = juce::Time::getMillisecondCounter();
        startTimerHz((int)animationFps);
    }
}

void GlowButton::stopAnimationIfPossible()
{
    // Keep animating if button is on and pulsing
    if (pulsingEnabled && getToggleState())
        return;

    // Check for ongoing animations
    if (std::abs(glowAmount - targetGlowAmount) > 0.001f)
        return;

    if (std::abs(hoverAmount - targetHoverAmount) > 0.001f)
        return;

    if (pressAmount > 0.001f)
        return;

    animating = false;
    stopTimer();
}

void GlowButton::updateAnimationState(float deltaTime)
{
    // Update glow amount
    if (glowAmount != targetGlowAmount)
    {
        float diff = targetGlowAmount - glowAmount;
        float change = diff * glowTransitionSpeed * deltaTime;

        if (std::abs(diff) < 0.01f)
            glowAmount = targetGlowAmount;
        else
            glowAmount += change;

        glowAmount = juce::jlimit(0.0f, 1.0f, glowAmount);
    }

    // Update hover amount
    if (hoverAmount != targetHoverAmount)
    {
        float diff = targetHoverAmount - hoverAmount;
        float change = diff * hoverTransitionSpeed * deltaTime;

        if (std::abs(diff) < 0.01f)
            hoverAmount = targetHoverAmount;
        else
            hoverAmount += change;

        hoverAmount = juce::jlimit(0.0f, 1.0f, hoverAmount);
    }

    // Update press amount (decay)
    if (pressAmount > 0.0f && !isMouseButtonDown())
    {
        pressAmount -= pressTransitionSpeed * deltaTime;
        pressAmount = juce::jmax(0.0f, pressAmount);
    }

    // Update pulse phase
    if (pulsingEnabled && getToggleState())
    {
        pulsePhase += pulseSpeed * deltaTime;
        if (pulsePhase > juce::MathConstants<float>::twoPi)
            pulsePhase -= juce::MathConstants<float>::twoPi;
    }

    // Update blob phase for organic shape
    if (irregularity > 0.01f)
    {
        blobPhase += blobSpeed * deltaTime;
        if (blobPhase > juce::MathConstants<float>::twoPi * 100.0f)
            blobPhase -= juce::MathConstants<float>::twoPi * 100.0f;
    }
}

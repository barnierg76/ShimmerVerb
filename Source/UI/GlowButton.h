#pragma once

#include <JuceHeader.h>
#include "UIHelpers.h"

/**
 * GlowButton - A toggle button with organic glow effects.
 *
 * Features:
 * - Soft pulsing glow when enabled
 * - Smooth state transitions
 * - Organic blob shape
 * - Configurable glow color and intensity
 */
class GlowButton : public juce::Button,
                   private juce::Timer
{
public:
    //==============================================================================
    // Button Styles
    //==============================================================================

    enum class Style
    {
        Toggle,         // Toggle button (default)
        Momentary,      // Returns to off when released
        Radio           // Part of a radio group
    };

    //==============================================================================
    // Constructor / Destructor
    //==============================================================================

    GlowButton();
    explicit GlowButton(const juce::String& buttonName);
    ~GlowButton() override;

    //==============================================================================
    // Configuration
    //==============================================================================

    /** Set the button style */
    void setButtonStyle(Style newStyle) { style = newStyle; }

    /** Get the current button style */
    Style getButtonStyle() const { return style; }

    /** Set the glow color when the button is on */
    void setGlowColour(juce::Colour colour) { glowColour = colour; repaint(); }

    /** Get the glow color */
    juce::Colour getGlowColour() const { return glowColour; }

    /** Set the background color */
    void setBackgroundColour(juce::Colour colour) { backgroundColour = colour; repaint(); }

    /** Set the text color */
    void setTextColour(juce::Colour colour) { textColour = colour; repaint(); }

    /** Set the glow intensity (0.0 - 1.0) */
    void setGlowIntensity(float intensity) { glowIntensity = juce::jlimit(0.0f, 1.0f, intensity); }

    /** Set the glow radius as a fraction of button size */
    void setGlowRadius(float radius) { glowRadiusFactor = juce::jlimit(0.2f, 2.0f, radius); }

    /** Enable or disable the pulsing animation when on */
    void setPulsingEnabled(bool enabled) { pulsingEnabled = enabled; }

    /** Set the organic shape irregularity (0.0 = rectangle, 0.1-0.15 = organic) */
    void setIrregularity(float irregularity) { this->irregularity = juce::jlimit(0.0f, 0.3f, irregularity); }

    //==============================================================================
    // Animation State Access
    //==============================================================================

    /** Get the current glow animation amount (0.0 - 1.0) */
    float getGlowAmount() const { return glowAmount; }

    /** Get the current pulse phase */
    float getPulsePhase() const { return pulsePhase; }

protected:
    //==============================================================================
    // Button Overrides
    //==============================================================================

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void clicked() override;
    void enablementChanged() override;

    //==============================================================================
    // Timer Callback
    //==============================================================================

    void timerCallback() override;

private:
    //==============================================================================
    // Animation Management
    //==============================================================================

    void startAnimation();
    void stopAnimationIfPossible();
    void updateAnimationState(float deltaTime);

    //==============================================================================
    // State
    //==============================================================================

    Style style = Style::Toggle;

    // Colors
    juce::Colour glowColour = UIHelpers::Colors::accentBlue;
    juce::Colour backgroundColour = UIHelpers::Colors::bgMid;
    juce::Colour textColour = UIHelpers::Colors::textBright;

    // Configuration
    float glowIntensity = 0.8f;
    float glowRadiusFactor = 0.6f;
    float irregularity = 0.08f;
    bool pulsingEnabled = true;

    // Animation state
    bool animating = false;
    float glowAmount = 0.0f;            // Current glow intensity (0.0 - 1.0)
    float targetGlowAmount = 0.0f;      // Target glow amount
    float hoverAmount = 0.0f;           // Hover highlight (0.0 - 1.0)
    float targetHoverAmount = 0.0f;
    float pressAmount = 0.0f;           // Press animation (0.0 - 1.0)
    float pulsePhase = 0.0f;            // For pulsing animation
    float blobPhase = 0.0f;             // For organic shape animation

    // Animation timing
    static constexpr float animationFps = 60.0f;
    static constexpr float glowTransitionSpeed = 6.0f;
    static constexpr float hoverTransitionSpeed = 10.0f;
    static constexpr float pressTransitionSpeed = 15.0f;
    static constexpr float pulseSpeed = 1.5f;
    static constexpr float blobSpeed = 0.3f;

    juce::uint32 lastAnimationTime = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GlowButton)
};

//==============================================================================
// GlowButtonAttachment - Helper for connecting to APVTS
//==============================================================================

using GlowButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

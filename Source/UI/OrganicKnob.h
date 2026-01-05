#pragma once

#include <JuceHeader.h>
#include "UIHelpers.h"

/**
 * OrganicKnob - An animated rotary slider with organic aesthetics.
 *
 * Features:
 * - Smooth 60fps animation for breathing and hover effects
 * - Value label that appears on hover with fade animation
 * - Glow intensity responds to value changes
 * - Custom suffix and formatting support
 */
class OrganicKnob : public juce::Slider,
                    private juce::Timer
{
public:
    //==============================================================================
    // Constructor / Destructor
    //==============================================================================

    OrganicKnob();
    explicit OrganicKnob(const juce::String& name);
    ~OrganicKnob() override;

    //==============================================================================
    // Configuration
    //==============================================================================

    /** Set whether to show the value label on hover */
    void setShowValueOnHover(bool shouldShow) { showValueOnHover = shouldShow; }

    /** Set the value suffix (e.g., "ms", "Hz", "%") */
    void setValueSuffix(const juce::String& suffix) { valueSuffix = suffix; }

    /** Set the number of decimal places to display */
    void setDecimalPlaces(int places) { decimalPlaces = juce::jmax(0, places); }

    /** Set custom value formatting function */
    void setValueFormatter(std::function<juce::String(double)> formatter) { valueFormatter = std::move(formatter); }

    /** Set the label text shown below the knob */
    void setLabel(const juce::String& labelText) { label = labelText; repaint(); }

    /** Get the current label text */
    const juce::String& getLabel() const { return label; }

    /** Enable or disable the breathing animation when idle */
    void setBreathingEnabled(bool enabled) { breathingEnabled = enabled; }

    //==============================================================================
    // Animation State Access (for LookAndFeel)
    //==============================================================================

    /** Get the current hover animation amount (0.0 - 1.0) */
    float getHoverAmount() const { return hoverAmount; }

    /** Get the current value change pulse amount (0.0 - 1.0) */
    float getValuePulseAmount() const { return valuePulseAmount; }

    /** Get the current breathing phase */
    float getBreathingPhase() const { return breathingPhase; }

    /** Check if the knob is currently animating */
    bool isAnimating() const { return animating; }

protected:
    //==============================================================================
    // Component Overrides
    //==============================================================================

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void valueChanged() override;

    //==============================================================================
    // Timer Callback
    //==============================================================================

    void timerCallback() override;

private:
    //==============================================================================
    // Value Display
    //==============================================================================

    juce::String getFormattedValue() const;

    //==============================================================================
    // Animation Management
    //==============================================================================

    void startAnimation();
    void stopAnimationIfPossible();
    void updateAnimationState(float deltaTime);

    //==============================================================================
    // State
    //==============================================================================

    // Display configuration
    juce::String valueSuffix;
    juce::String label;
    int decimalPlaces = 1;
    bool showValueOnHover = true;
    bool breathingEnabled = true;
    std::function<juce::String(double)> valueFormatter;

    // Animation state
    bool animating = false;
    float hoverAmount = 0.0f;           // 0.0 = not hovered, 1.0 = fully hovered
    float targetHoverAmount = 0.0f;
    float valuePulseAmount = 0.0f;      // Pulses when value changes
    float breathingPhase = 0.0f;
    float valueLabelOpacity = 0.0f;

    // Animation timing
    static constexpr float animationFps = 60.0f;
    static constexpr float hoverTransitionSpeed = 8.0f;      // Speed of hover fade in/out
    static constexpr float valuePulseDecay = 4.0f;           // How quickly value pulse fades
    static constexpr float breathingSpeed = 0.8f;            // Speed of breathing animation
    static constexpr float labelFadeSpeed = 6.0f;            // Speed of label fade in/out

    juce::uint32 lastAnimationTime = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrganicKnob)
};

//==============================================================================
// OrganicKnobAttachment - Helper for connecting to APVTS
//==============================================================================

using OrganicKnobAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

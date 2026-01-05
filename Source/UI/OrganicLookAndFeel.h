#pragma once

#include <JuceHeader.h>
#include "UIHelpers.h"

/**
 * OrganicLookAndFeel - A custom LookAndFeel with organic, fluid aesthetic.
 *
 * Features:
 * - Organic blob-shaped knobs (not perfect circles)
 * - Soft glow effects around active elements
 * - Gradient value arcs with smooth transitions
 * - Pillow-like sliders with soft shadows
 * - Animation support for breathing effects
 */
class OrganicLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OrganicLookAndFeel();
    ~OrganicLookAndFeel() override;

    //==============================================================================
    // Animation State (for breathing effects)
    //==============================================================================

    /** Update the animation phase - call this from a Timer at ~60fps */
    void updateAnimationPhase(float deltaTime);

    /** Get current animation phase for breathing effects */
    float getAnimationPhase() const { return animationPhase; }

    /** Set the animation speed multiplier */
    void setAnimationSpeed(float speed) { animationSpeed = speed; }

    //==============================================================================
    // Rotary Slider Drawing
    //==============================================================================

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    //==============================================================================
    // Linear Slider Drawing
    //==============================================================================

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    //==============================================================================
    // Button Drawing
    //==============================================================================

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    //==============================================================================
    // ComboBox Drawing
    //==============================================================================

    void drawComboBox(juce::Graphics& g,
                      int width, int height,
                      bool isButtonDown,
                      int buttonX, int buttonY,
                      int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    //==============================================================================
    // Label Drawing
    //==============================================================================

    void drawLabel(juce::Graphics& g, juce::Label& label) override;

    //==============================================================================
    // Colors and Configuration
    //==============================================================================

    /** Get the primary accent color */
    juce::Colour getPrimaryAccent() const { return UIHelpers::Colors::accentBlue; }

    /** Get the secondary accent color */
    juce::Colour getSecondaryAccent() const { return UIHelpers::Colors::accentCyan; }

    /** Set knob irregularity (0.0 = perfect circle, 0.1-0.15 = organic) */
    void setKnobIrregularity(float irregularity) { knobIrregularity = juce::jlimit(0.0f, 0.3f, irregularity); }

    /** Set glow intensity (0.0 = no glow, 1.0 = full glow) */
    void setGlowIntensity(float intensity) { glowIntensity = juce::jlimit(0.0f, 1.0f, intensity); }

private:
    //==============================================================================
    // Animation State
    //==============================================================================
    float animationPhase = 0.0f;
    float animationSpeed = 1.0f;

    //==============================================================================
    // Configuration
    //==============================================================================
    float knobIrregularity = 0.08f;
    float glowIntensity = 0.8f;

    //==============================================================================
    // Internal Drawing Helpers
    //==============================================================================

    void drawKnobBody(juce::Graphics& g,
                      juce::Rectangle<float> bounds,
                      float irregularity,
                      float phase,
                      bool isEnabled,
                      bool isHovered);

    void drawKnobValueArc(juce::Graphics& g,
                          juce::Rectangle<float> bounds,
                          float startAngle,
                          float endAngle,
                          float valueAngle);

    void drawKnobIndicator(juce::Graphics& g,
                           juce::Rectangle<float> bounds,
                           float angle);

    void drawKnobGlow(juce::Graphics& g,
                      juce::Rectangle<float> bounds,
                      float intensity,
                      juce::Colour colour);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrganicLookAndFeel)
};

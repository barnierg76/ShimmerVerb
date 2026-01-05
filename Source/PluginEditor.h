#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/OrganicLookAndFeel.h"
#include "UI/OrganicKnob.h"
#include "UI/GlowButton.h"
#include "UI/AudioVisualizer.h"
#include "UI/UIHelpers.h"

class ShimmerVerbEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit ShimmerVerbEditor(ShimmerVerbProcessor&);
    ~ShimmerVerbEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // Public access to visualizer for audio thread updates
    AudioVisualizer& getVisualizer() { return visualizer; }

private:
    //==========================================================================
    // Timer Callback for LookAndFeel animation
    //==========================================================================
    void timerCallback() override;

    //==========================================================================
    // Member Variables
    //==========================================================================
    ShimmerVerbProcessor& processorRef;

    // Custom LookAndFeel
    std::unique_ptr<OrganicLookAndFeel> lookAndFeel;

    // Audio Visualizer
    AudioVisualizer visualizer;

    //==========================================================================
    // Knobs (9 parameters in 3x3 grid)
    //==========================================================================
    // Row 1
    OrganicKnob mixKnob;
    OrganicKnob decayKnob;
    OrganicKnob shimmerKnob;

    // Row 2
    OrganicKnob pitchKnob;
    OrganicKnob dampingKnob;
    OrganicKnob preDelayKnob;

    // Row 3
    OrganicKnob modDepthKnob;
    OrganicKnob modRateKnob;
    OrganicKnob widthKnob;

    //==========================================================================
    // APVTS Attachments
    //==========================================================================
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> shimmerAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dampingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preDelayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAttachment;

    //==========================================================================
    // Animation timing
    //==========================================================================
    juce::uint32 lastAnimationTime = 0;
    static constexpr float targetFps = 60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShimmerVerbEditor)
};

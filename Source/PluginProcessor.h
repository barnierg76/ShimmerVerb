#pragma once

#include <JuceHeader.h>
#include "DSP/ShimmerEngine.h"

class ShimmerVerbProcessor : public juce::AudioProcessor
{
public:
    ShimmerVerbProcessor();
    ~ShimmerVerbProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    // Get the current editor (may be nullptr if no editor is open)
    class ShimmerVerbEditor* getActiveEditor() const;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts;

    // Smoothed parameters for zipper-free automation
    juce::SmoothedValue<float> mixSmoothed;
    juce::SmoothedValue<float> decaySmoothed;
    juce::SmoothedValue<float> shimmerSmoothed;
    juce::SmoothedValue<float> pitchShiftSmoothed;
    juce::SmoothedValue<float> dampingSmoothed;
    juce::SmoothedValue<float> preDelaySmoothed;
    juce::SmoothedValue<float> modDepthSmoothed;
    juce::SmoothedValue<float> modRateSmoothed;
    juce::SmoothedValue<float> widthSmoothed;

    double currentSampleRate = 44100.0;

    // Main DSP engine
    shimmerverb::ShimmerEngine shimmerEngine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShimmerVerbProcessor)
};

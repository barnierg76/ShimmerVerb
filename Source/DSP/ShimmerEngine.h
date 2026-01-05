/*
  ==============================================================================

    ShimmerEngine.h
    ShimmerVerb - Shimmer Feedback Engine

    Main DSP engine that combines DiffusionNetwork and PitchShifter
    into a cohesive shimmer reverb effect.

    Signal Flow:
    +---------+     +------------------+     +-----------+
    |  Input  | --> | DiffusionNetwork | --> |   Mix     | --> Output
    +---------+     +------------------+     +-----------+
                           ^     |
                           |     v
                    +------+-----+------+
                    |                   |
                    |   Feedback Path   |
                    |                   |
                    |  +-------------+  |
                    +--| PitchShifter|<-+
                       +-------------+
                            ^
                            |
                       shimmer amount
                       controls blend

    The shimmer effect:
    1. Dry input goes through reverb (DiffusionNetwork)
    2. Reverb output is pitch-shifted
    3. Pitch-shifted signal is fed back into the reverb
    4. Shimmer parameter controls how much pitch-shifted signal goes back
    5. Final output is wet/dry mix of original input and reverb

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DiffusionNetwork.h"
#include "PitchShifter.h"

namespace shimmerverb {

//==============================================================================
/**
    ShimmerEngine - Complete shimmer reverb processing engine.

    Combines the DiffusionNetwork reverb with PitchShifter in a feedback
    configuration to create the classic "shimmer" effect.
*/
class ShimmerEngine
{
public:
    ShimmerEngine();
    ~ShimmerEngine() = default;

    //==========================================================================
    /** Prepare the engine for playback. */
    void prepare(double sampleRate, int maxBlockSize);

    /** Reset all internal state. */
    void reset();

    //==========================================================================
    /**
        Process stereo audio with shimmer reverb effect.
        @param buffer Audio buffer to process (will be modified in-place)
        @param mix Wet/dry mix (0-100%)
        @param decay Reverb decay time in seconds
        @param shimmer Shimmer feedback amount (0-100%)
        @param pitchShift Pitch shift in semitones
        @param damping High-frequency damping (0-100%)
        @param preDelay Pre-delay time in ms
        @param modDepth Modulation depth (0-100%)
        @param modRate Modulation rate in Hz
        @param width Stereo width (0-100%)
    */
    void process(juce::AudioBuffer<float>& buffer,
                 float mix,
                 float decay,
                 float shimmer,
                 float pitchShift,
                 float damping,
                 float preDelay,
                 float modDepth,
                 float modRate,
                 float width);

private:
    //==========================================================================
    // DSP Components

    // Main reverb processor
    DiffusionNetwork reverb;

    // Stereo pitch shifters for shimmer effect
    PitchShifter pitchShifterL;
    PitchShifter pitchShifterR;

    //==========================================================================
    // Feedback buffers
    // Store the pitch-shifted output to feed back into the reverb

    std::vector<float> feedbackBufferL;
    std::vector<float> feedbackBufferR;

    //==========================================================================
    // State

    double currentSampleRate = 44100.0;
    int maxBlockSize = 512;

    // Previous parameters for change detection
    float lastPitchShift = 12.0f;
    float lastDamping = 50.0f;
    float lastDecay = 2.0f;
    float lastModDepth = 20.0f;
    float lastModRate = 0.5f;
    float lastPreDelay = 20.0f;
    float lastWidth = 100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShimmerEngine)
};

} // namespace shimmerverb

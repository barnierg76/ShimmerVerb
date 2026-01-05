/*
  ==============================================================================

    ShimmerEngine.cpp
    ShimmerVerb - Shimmer Feedback Engine Implementation

  ==============================================================================
*/

#include "ShimmerEngine.h"

namespace shimmerverb {

//==============================================================================
ShimmerEngine::ShimmerEngine()
{
}

//==============================================================================
void ShimmerEngine::prepare(double sampleRate, int blockSize)
{
    currentSampleRate = sampleRate;
    maxBlockSize = blockSize;

    // Prepare the reverb
    reverb.prepare(sampleRate, blockSize);

    // Prepare the pitch shifters
    pitchShifterL.prepare(sampleRate, blockSize);
    pitchShifterR.prepare(sampleRate, blockSize);

    // Allocate feedback buffers
    feedbackBufferL.resize(static_cast<size_t>(blockSize), 0.0f);
    feedbackBufferR.resize(static_cast<size_t>(blockSize), 0.0f);

    // Reset all state
    reset();
}

//==============================================================================
void ShimmerEngine::reset()
{
    reverb.reset();
    pitchShifterL.reset();
    pitchShifterR.reset();

    std::fill(feedbackBufferL.begin(), feedbackBufferL.end(), 0.0f);
    std::fill(feedbackBufferR.begin(), feedbackBufferR.end(), 0.0f);
}

//==============================================================================
void ShimmerEngine::process(juce::AudioBuffer<float>& buffer,
                             float mix,
                             float decay,
                             float shimmer,
                             float pitchShift,
                             float damping,
                             float preDelay,
                             float modDepth,
                             float modRate,
                             float width)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels < 1 || numSamples == 0)
        return;

    // Ensure feedback buffers are large enough
    if (static_cast<int>(feedbackBufferL.size()) < numSamples)
    {
        feedbackBufferL.resize(static_cast<size_t>(numSamples), 0.0f);
        feedbackBufferR.resize(static_cast<size_t>(numSamples), 0.0f);
    }

    //==========================================================================
    // Update reverb parameters (only when changed to reduce CPU)

    if (std::abs(decay - lastDecay) > 0.001f)
    {
        reverb.setDecay(decay);
        lastDecay = decay;
    }

    if (std::abs(damping - lastDamping) > 0.1f)
    {
        reverb.setDamping(damping);
        lastDamping = damping;
    }

    if (std::abs(preDelay - lastPreDelay) > 0.1f)
    {
        reverb.setPreDelay(preDelay);
        lastPreDelay = preDelay;
    }

    if (std::abs(modDepth - lastModDepth) > 0.1f)
    {
        reverb.setModDepth(modDepth);
        lastModDepth = modDepth;
    }

    if (std::abs(modRate - lastModRate) > 0.01f)
    {
        reverb.setModRate(modRate);
        lastModRate = modRate;
    }

    if (std::abs(width - lastWidth) > 0.1f)
    {
        reverb.setWidth(width);
        lastWidth = width;
    }

    // Update pitch shifter parameters
    if (std::abs(pitchShift - lastPitchShift) > 0.05f)
    {
        pitchShifterL.setPitchSemitones(pitchShift);
        pitchShifterR.setPitchSemitones(pitchShift);
        lastPitchShift = pitchShift;
    }

    //==========================================================================
    // Normalize parameters to 0-1 range

    const float mixNorm = mix * 0.01f;        // 0-100% -> 0-1
    const float shimmerNorm = shimmer * 0.01f; // 0-100% -> 0-1

    //==========================================================================
    // Create working buffer for reverb processing
    // We need to add the shimmer feedback to the input before processing

    juce::AudioBuffer<float> reverbBuffer(numChannels, numSamples);

    // Get channel pointers
    auto* inputL = buffer.getReadPointer(0);
    auto* inputR = numChannels > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0);

    auto* reverbL = reverbBuffer.getWritePointer(0);
    auto* reverbR = numChannels > 1 ? reverbBuffer.getWritePointer(1) : reverbBuffer.getWritePointer(0);

    //==========================================================================
    // Mix input with shimmer feedback for reverb input
    //
    // reverbInput = dryInput + (shimmer * pitchShiftedFeedback)
    //
    // This creates the feedback loop where pitch-shifted reverb output
    // is fed back into the reverb input.

    for (int i = 0; i < numSamples; ++i)
    {
        // Shimmer feedback - moderate gain to prevent runaway with FDN's internal feedback
        const float feedbackGain = 0.45f;

        // Get feedback and apply soft limiting to prevent buildup
        float fbL = feedbackBufferL[static_cast<size_t>(i)];
        float fbR = feedbackBufferR[static_cast<size_t>(i)];

        // Soft limit feedback before mixing (prevents exponential buildup)
        fbL = std::tanh(fbL * 1.5f) * 0.67f;
        fbR = std::tanh(fbR * 1.5f) * 0.67f;

        const float shimmerFeedbackL = fbL * shimmerNorm * feedbackGain;
        const float shimmerFeedbackR = fbR * shimmerNorm * feedbackGain;

        // Mix input with controlled feedback
        reverbL[i] = inputL[i] + shimmerFeedbackL;
        reverbR[i] = inputR[i] + shimmerFeedbackR;
    }

    //==========================================================================
    // Process through reverb

    reverb.process(reverbBuffer);

    //==========================================================================
    // Pitch shift the reverb output for the next feedback cycle
    //
    // We process the reverb output through pitch shifters and store
    // the result in the feedback buffers for the next block.

    // Create temporary buffers for pitch shifting
    std::vector<float> pitchInputL(static_cast<size_t>(numSamples));
    std::vector<float> pitchInputR(static_cast<size_t>(numSamples));

    // Copy reverb output to pitch shifter input
    std::memcpy(pitchInputL.data(), reverbL, static_cast<size_t>(numSamples) * sizeof(float));
    std::memcpy(pitchInputR.data(), reverbR, static_cast<size_t>(numSamples) * sizeof(float));

    // Process through pitch shifters
    // Output goes directly into feedback buffers for next iteration
    pitchShifterL.process(pitchInputL.data(), feedbackBufferL.data(), numSamples);
    pitchShifterR.process(pitchInputR.data(), feedbackBufferR.data(), numSamples);

    //==========================================================================
    // Final wet/dry mix
    //
    // output = (1 - mix) * dryInput + mix * reverbOutput

    auto* outputL = buffer.getWritePointer(0);
    auto* outputR = numChannels > 1 ? buffer.getWritePointer(1) : buffer.getWritePointer(0);

    const float dryGain = 1.0f - mixNorm;
    const float wetGain = mixNorm; // Unity gain - reverb is already at good level

    for (int i = 0; i < numSamples; ++i)
    {
        // Mix dry and wet
        float outL = inputL[i] * dryGain + reverbL[i] * wetGain;
        float outR = inputR[i] * dryGain + reverbR[i] * wetGain;

        // Gentle soft clipping only when approaching limits
        // This preserves dynamics while preventing harsh digital clipping
        const float threshold = 0.95f;
        if (std::abs(outL) > threshold)
            outL = threshold * std::tanh(outL / threshold);
        if (std::abs(outR) > threshold)
            outR = threshold * std::tanh(outR / threshold);

        outputL[i] = outL;

        if (numChannels > 1)
        {
            outputR[i] = outR;
        }
    }
}

} // namespace shimmerverb

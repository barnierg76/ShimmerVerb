/*
  ==============================================================================

    PitchShifter.cpp
    ShimmerVerb - Granular Pitch Shifter Implementation

  ==============================================================================
*/

#include "PitchShifter.h"

namespace shimmerverb {

//==============================================================================
PitchShifter::PitchShifter()
{
    initializeWindowTable();
}

void PitchShifter::initializeWindowTable()
{
    // Pre-compute Hann window lookup table for efficient processing
    // Hann window: 0.5 * (1 - cos(2 * pi * n / (N - 1)))
    for (int i = 0; i < kWindowTableSize; ++i)
    {
        float phase = static_cast<float>(i) / static_cast<float>(kWindowTableSize - 1);
        windowTable[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phase));
    }
}

void PitchShifter::prepare(double newSampleRate, int maxBlockSize)
{
    juce::ignoreUnused(maxBlockSize);

    sampleRate = newSampleRate;

    // Calculate buffer size (200ms capacity for safety margin)
    bufferSize = static_cast<int>(sampleRate * kBufferSizeMs / 1000.0);
    circularBuffer.resize(static_cast<size_t>(bufferSize), 0.0f);

    // Calculate grain timing
    grainSizeSamples = static_cast<int>(sampleRate * grainSizeMs / 1000.0);
    grainSpacingSamples = grainSizeSamples / kNumGrains; // 75% overlap

    // Initialize smoothed pitch ratio (50ms ramp for smooth changes)
    smoothedPitchRatio.reset(sampleRate, 0.05);
    smoothedPitchRatio.setCurrentAndTargetValue(pitchRatio);

    reset();
}

void PitchShifter::reset()
{
    // Clear circular buffer
    std::fill(circularBuffer.begin(), circularBuffer.end(), 0.0f);
    writePosition = 0;

    // Reset all grains
    for (auto& grain : grains)
    {
        grain.reset();
    }

    // Reset grain scheduling
    samplesUntilNextGrain = 0;
    nextGrainIndex = 0;

    // Reset smoothed value
    smoothedPitchRatio.setCurrentAndTargetValue(pitchRatio);
}

void PitchShifter::setPitchSemitones(float semitones)
{
    // Clamp to valid range
    semitones = juce::jlimit(-12.0f, 24.0f, semitones);

    // Convert semitones to ratio: ratio = 2^(semitones/12)
    pitchRatio = std::pow(2.0f, semitones / 12.0f);
    smoothedPitchRatio.setTargetValue(pitchRatio);
}

void PitchShifter::setGrainSize(float grainSizeMsNew)
{
    grainSizeMs = juce::jlimit(kMinGrainSizeMs, kMaxGrainSizeMs, grainSizeMsNew);
    grainSizeSamples = static_cast<int>(sampleRate * grainSizeMs / 1000.0);
    grainSpacingSamples = grainSizeSamples / kNumGrains;
}

void PitchShifter::setTimingRandomization(float randomMs)
{
    timingRandomMs = juce::jlimit(0.0f, 10.0f, randomMs);
}

float PitchShifter::getWindowValue(float windowPos) const
{
    // Clamp position to valid range
    windowPos = juce::jlimit(0.0f, 1.0f, windowPos);

    // Linear interpolation in window table
    float floatIndex = windowPos * static_cast<float>(kWindowTableSize - 1);
    int index0 = static_cast<int>(floatIndex);
    int index1 = std::min(index0 + 1, kWindowTableSize - 1);
    float frac = floatIndex - static_cast<float>(index0);

    return windowTable[static_cast<size_t>(index0)] * (1.0f - frac) +
           windowTable[static_cast<size_t>(index1)] * frac;
}

float PitchShifter::readFromBuffer(double position) const
{
    // Wrap position to buffer bounds
    while (position < 0.0)
        position += static_cast<double>(bufferSize);
    while (position >= static_cast<double>(bufferSize))
        position -= static_cast<double>(bufferSize);

    // Linear interpolation for fractional sample positions
    int index0 = static_cast<int>(position);
    int index1 = (index0 + 1) % bufferSize;
    double frac = position - static_cast<double>(index0);

    return static_cast<float>(
        circularBuffer[static_cast<size_t>(index0)] * (1.0 - frac) +
        circularBuffer[static_cast<size_t>(index1)] * frac);
}

void PitchShifter::writeToBuffer(float sample)
{
    circularBuffer[static_cast<size_t>(writePosition)] = sample;
    writePosition = (writePosition + 1) % bufferSize;
}

int PitchShifter::getRandomTimingOffset()
{
    if (timingRandomMs <= 0.0f)
        return 0;

    // Generate random offset in range [-randomMs, +randomMs]
    int maxOffsetSamples = static_cast<int>(sampleRate * timingRandomMs / 1000.0);
    return random.nextInt(juce::Range<int>(-maxOffsetSamples, maxOffsetSamples + 1));
}

void PitchShifter::triggerGrain(int grainIndex)
{
    Grain& grain = grains[static_cast<size_t>(grainIndex)];

    // Calculate grain size with timing randomization
    int randomOffset = getRandomTimingOffset();
    grain.grainSamples = grainSizeSamples + randomOffset;

    // Ensure minimum grain size
    grain.grainSamples = std::max(grain.grainSamples, grainSizeSamples / 2);

    // Start reading from a position behind the write position
    // This gives us latency but ensures we have audio to read
    // Read position starts at (writePosition - grainSizeSamples)
    double readOffset = static_cast<double>(grainSizeSamples);
    grain.readPosition = static_cast<double>(writePosition) - readOffset;

    // Wrap to valid buffer range
    while (grain.readPosition < 0.0)
        grain.readPosition += static_cast<double>(bufferSize);

    grain.windowPosition = 0.0;
    grain.grainPhase = 0.0f;
    grain.active = true;
}

float PitchShifter::processGrain(Grain& grain)
{
    if (!grain.active)
        return 0.0f;

    // Get current smoothed pitch ratio
    float currentRatio = smoothedPitchRatio.getNextValue();

    // Calculate window position (0 to 1 through the grain)
    float windowPos = grain.grainPhase / static_cast<float>(grain.grainSamples);

    // Get window amplitude
    float windowAmp = getWindowValue(windowPos);

    // Read sample from buffer with interpolation
    float sample = readFromBuffer(grain.readPosition);

    // Apply window
    float output = sample * windowAmp;

    // Advance read position at pitch ratio speed
    // For pitch up (ratio > 1), we read faster through the buffer
    // For pitch down (ratio < 1), we read slower
    grain.readPosition += static_cast<double>(currentRatio);

    // Wrap read position
    while (grain.readPosition >= static_cast<double>(bufferSize))
        grain.readPosition -= static_cast<double>(bufferSize);
    while (grain.readPosition < 0.0)
        grain.readPosition += static_cast<double>(bufferSize);

    // Advance grain phase
    grain.grainPhase += 1.0f;

    // Check if grain has completed
    if (grain.grainPhase >= static_cast<float>(grain.grainSamples))
    {
        grain.active = false;
    }

    return output;
}

void PitchShifter::process(float* data, int numSamples)
{
    // Process in-place by using same buffer for input and output
    for (int i = 0; i < numSamples; ++i)
    {
        // Write input to circular buffer
        writeToBuffer(data[i]);

        // Check if it's time to trigger a new grain
        if (samplesUntilNextGrain <= 0)
        {
            triggerGrain(nextGrainIndex);
            nextGrainIndex = (nextGrainIndex + 1) % kNumGrains;
            samplesUntilNextGrain = grainSpacingSamples;
        }
        samplesUntilNextGrain--;

        // Sum output from all active grains
        float output = 0.0f;
        for (auto& grain : grains)
        {
            output += processGrain(grain);
        }

        // Normalize output (4 overlapping grains with Hann windows sum to approximately 2.0)
        // The exact normalization factor for 4 Hann-windowed grains with 75% overlap is ~2.0
        output *= 0.5f;

        data[i] = output;
    }
}

void PitchShifter::process(const float* input, float* output, int numSamples)
{
    for (int i = 0; i < numSamples; ++i)
    {
        // Write input to circular buffer
        writeToBuffer(input[i]);

        // Check if it's time to trigger a new grain
        if (samplesUntilNextGrain <= 0)
        {
            triggerGrain(nextGrainIndex);
            nextGrainIndex = (nextGrainIndex + 1) % kNumGrains;
            samplesUntilNextGrain = grainSpacingSamples;
        }
        samplesUntilNextGrain--;

        // Sum output from all active grains
        float outputSample = 0.0f;
        for (auto& grain : grains)
        {
            outputSample += processGrain(grain);
        }

        // Normalize output
        outputSample *= 0.5f;

        output[i] = outputSample;
    }
}

} // namespace shimmerverb

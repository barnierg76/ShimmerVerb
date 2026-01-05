/*
  ==============================================================================

    DiffusionNetwork.h
    ShimmerVerb - Lush Reverb Diffusion Network

    A high-quality reverb core featuring:
    - 4-stage allpass diffuser with prime-number delays
    - 8-line Feedback Delay Network (FDN) with Hadamard mixing
    - Per-line lowpass damping filters
    - Sinusoidal delay modulation for lush chorusing
    - Full stereo processing with width control

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace shimmerverb {

//==============================================================================
/**
    Simple one-pole lowpass filter for damping.
    Efficient and smooth for reverb tail absorption.
*/
class OnePoleFilter
{
public:
    OnePoleFilter() = default;

    void setCoefficient(float coefficient) noexcept
    {
        // coefficient: 0 = no filtering, 1 = maximum filtering
        a0 = 1.0f - coefficient;
        b1 = coefficient;
    }

    void setCutoffFrequency(float cutoffHz, float sampleRate) noexcept
    {
        // Convert frequency to coefficient using bilinear approximation
        const float omega = juce::MathConstants<float>::twoPi * cutoffHz / sampleRate;
        b1 = std::exp(-omega);
        a0 = 1.0f - b1;
    }

    float process(float input) noexcept
    {
        z1 = input * a0 + z1 * b1;
        return z1;
    }

    void reset() noexcept
    {
        z1 = 0.0f;
    }

private:
    float a0 = 1.0f;
    float b1 = 0.0f;
    float z1 = 0.0f;
};

//==============================================================================
/**
    Allpass filter stage for diffusion.
    Uses nested allpass topology for smooth, colorless diffusion.
*/
class AllpassDiffuser
{
public:
    AllpassDiffuser() = default;

    void prepare(int maxDelaySamples)
    {
        delayLine.resize(static_cast<size_t>(maxDelaySamples), 0.0f);
        maxDelay = maxDelaySamples;
        reset();
    }

    void setDelayTime(int samples) noexcept
    {
        delaySamples = juce::jlimit(1, maxDelay - 1, samples);
    }

    void setFeedback(float fb) noexcept
    {
        feedback = juce::jlimit(-0.95f, 0.95f, fb);
    }

    float process(float input) noexcept
    {
        // Read from delay line
        const float delayed = delayLine[static_cast<size_t>(readIndex)];

        // Allpass: output = -g*input + delayed + g*(delayed feedback path)
        const float output = -feedback * input + delayed;
        const float toDelay = input + feedback * delayed;

        // Write to delay line
        delayLine[static_cast<size_t>(writeIndex)] = toDelay;

        // Advance indices
        if (++writeIndex >= delaySamples)
            writeIndex = 0;
        if (++readIndex >= delaySamples)
            readIndex = 0;

        return output;
    }

    void reset() noexcept
    {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        writeIndex = 0;
        readIndex = 1;
    }

private:
    std::vector<float> delayLine;
    int maxDelay = 0;
    int delaySamples = 1;
    int writeIndex = 0;
    int readIndex = 1;
    float feedback = 0.5f;
};

//==============================================================================
/**
    Modulated delay line with cubic interpolation.
    Provides smooth modulation for lush chorusing without artifacts.
*/
class ModulatedDelayLine
{
public:
    ModulatedDelayLine() = default;

    void prepare(int maxDelaySamples)
    {
        // Add extra samples for interpolation safety
        delayLine.resize(static_cast<size_t>(maxDelaySamples + 4), 0.0f);
        maxDelay = maxDelaySamples;
        reset();
    }

    void setDelay(float samples) noexcept
    {
        delayTime = juce::jlimit(1.0f, static_cast<float>(maxDelay - 2), samples);
    }

    float process(float input) noexcept
    {
        // Write input to delay line
        delayLine[static_cast<size_t>(writeIndex)] = input;

        // Calculate read position with fractional delay
        float readPos = static_cast<float>(writeIndex) - delayTime;
        if (readPos < 0.0f)
            readPos += static_cast<float>(delayLine.size());

        // Cubic Hermite interpolation for smooth modulation
        const int readIndex0 = static_cast<int>(readPos);
        const float frac = readPos - static_cast<float>(readIndex0);

        const int size = static_cast<int>(delayLine.size());
        const int i0 = (readIndex0 - 1 + size) % size;
        const int i1 = readIndex0 % size;
        const int i2 = (readIndex0 + 1) % size;
        const int i3 = (readIndex0 + 2) % size;

        const float y0 = delayLine[static_cast<size_t>(i0)];
        const float y1 = delayLine[static_cast<size_t>(i1)];
        const float y2 = delayLine[static_cast<size_t>(i2)];
        const float y3 = delayLine[static_cast<size_t>(i3)];

        // Cubic Hermite interpolation
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        const float output = ((c3 * frac + c2) * frac + c1) * frac + c0;

        // Advance write index
        if (++writeIndex >= static_cast<int>(delayLine.size()))
            writeIndex = 0;

        return output;
    }

    void reset() noexcept
    {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        writeIndex = 0;
    }

private:
    std::vector<float> delayLine;
    int maxDelay = 0;
    int writeIndex = 0;
    float delayTime = 1.0f;
};

//==============================================================================
/**
    Low-frequency oscillator for delay modulation.
    Provides smooth sinusoidal modulation.
*/
class LFO
{
public:
    LFO() = default;

    void prepare(double sampleRate) noexcept
    {
        this->sampleRate = sampleRate;
        updateIncrement();
    }

    void setFrequency(float hz) noexcept
    {
        frequency = hz;
        updateIncrement();
    }

    void setPhase(float normalizedPhase) noexcept
    {
        phase = normalizedPhase * juce::MathConstants<float>::twoPi;
    }

    float process() noexcept
    {
        const float output = std::sin(phase);
        phase += phaseIncrement;
        if (phase >= juce::MathConstants<float>::twoPi)
            phase -= juce::MathConstants<float>::twoPi;
        return output;
    }

    void reset() noexcept
    {
        phase = 0.0f;
    }

private:
    void updateIncrement() noexcept
    {
        phaseIncrement = juce::MathConstants<float>::twoPi * frequency / static_cast<float>(sampleRate);
    }

    double sampleRate = 44100.0;
    float frequency = 1.0f;
    float phase = 0.0f;
    float phaseIncrement = 0.0f;
};

//==============================================================================
/**
    DiffusionNetwork - Main reverb processor.

    Architecture:
    1. Pre-delay stage
    2. Input diffusion (4x allpass)
    3. Feedback Delay Network (8 lines with Hadamard mixing)
    4. Output tap mixing for stereo width
*/
class DiffusionNetwork
{
public:
    DiffusionNetwork();
    ~DiffusionNetwork() = default;

    //==========================================================================
    /** Prepare the processor for playback. */
    void prepare(double sampleRate, int maxBlockSize);

    /** Reset all internal state (clear delay lines, etc). */
    void reset();

    //==========================================================================
    /** Process stereo audio in-place. */
    void process(juce::AudioBuffer<float>& buffer);

    //==========================================================================
    // Parameter setters (call from audio thread with smoothed values)

    /** Set reverb decay time in seconds (0.1-10s). */
    void setDecay(float decaySeconds);

    /** Set high-frequency damping (0-100%). */
    void setDamping(float dampingPercent);

    /** Set modulation depth (0-100%). */
    void setModDepth(float depthPercent);

    /** Set modulation rate in Hz (0.1-5Hz). */
    void setModRate(float rateHz);

    /** Set pre-delay time in milliseconds (0-200ms). */
    void setPreDelay(float delayMs);

    /** Set stereo width (0-100%). */
    void setWidth(float widthPercent);

private:
    //==========================================================================
    // Internal methods

    void processMonoToStereo(float inputL, float inputR, float& outputL, float& outputR);
    void updateDampingFilters();
    void updateFeedbackGain();
    float calculateFeedbackGain(float decaySeconds, float delaySamples) const;

    //==========================================================================
    // Constants

    static constexpr int kNumAllpassStages = 4;
    static constexpr int kNumFDNDelays = 8;

    // Prime-number delay times for allpass diffusers (at 44.1kHz reference)
    static constexpr std::array<int, kNumAllpassStages> kAllpassDelays = {142, 379, 677, 1051};

    // Mutually prime delay times for FDN (at 44.1kHz reference)
    static constexpr std::array<int, kNumFDNDelays> kFDNDelays = {
        1087, 1283, 1499, 1709, 1901, 2089, 2311, 2531
    };

    // Hadamard matrix (8x8) for FDN mixing - normalized
    // H8 = 1/sqrt(8) * Hadamard(8)
    static constexpr float kHadamardScale = 0.353553390593f; // 1/sqrt(8)

    //==========================================================================
    // State

    double currentSampleRate = 44100.0;
    int maxBlockSize = 512;

    // Parameters (smoothed externally, stored here for processing)
    float decayTime = 2.0f;
    float dampingAmount = 50.0f;
    float modDepth = 20.0f;
    float modRate = 0.5f;
    float preDelayTime = 20.0f;
    float stereoWidth = 100.0f;

    // Computed values
    float feedbackGain = 0.5f;
    float dampingCutoff = 8000.0f;
    float modulationSamples = 3.0f;

    //==========================================================================
    // DSP Components

    // Pre-delay (stereo)
    ModulatedDelayLine preDelayL;
    ModulatedDelayLine preDelayR;

    // Input diffusion (stereo, 4 stages each)
    std::array<AllpassDiffuser, kNumAllpassStages> diffusersL;
    std::array<AllpassDiffuser, kNumAllpassStages> diffusersR;

    // FDN delay lines
    std::array<ModulatedDelayLine, kNumFDNDelays> fdnDelays;

    // FDN damping filters (one per delay line)
    std::array<OnePoleFilter, kNumFDNDelays> fdnDamping;

    // Modulation LFOs (one per FDN delay, with phase offsets)
    std::array<LFO, kNumFDNDelays> fdnLFOs;

    // FDN state (output of each delay line from previous sample)
    std::array<float, kNumFDNDelays> fdnState;

    // Scaled delay times for current sample rate
    std::array<int, kNumAllpassStages> scaledAllpassDelays;
    std::array<float, kNumFDNDelays> scaledFDNDelays;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DiffusionNetwork)
};

} // namespace shimmerverb

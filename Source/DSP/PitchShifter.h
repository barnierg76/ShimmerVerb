/*
  ==============================================================================

    PitchShifter.h
    ShimmerVerb - Granular Pitch Shifter

    A smooth granular pitch shifter optimized for reverb tail processing.
    Uses overlapping grains with Hann windowing for artifact-free pitch shifting.

    Design:
    - 4 overlapping grains (75% overlap)
    - Configurable grain size (30-50ms, default 40ms)
    - Hann window for smooth crossfades
    - Slight timing randomization (+/-5ms) for organic feel
    - Circular buffer with 200ms capacity

    Pitch range: -12 to +24 semitones

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace shimmerverb {

//==============================================================================
/**
    GranularPitchShifter - Phase vocoder-style pitch shifter using overlapping grains.

    Designed specifically for processing reverb tails in shimmer effects.
    Produces ethereal, clean octave-up tones perfect for ambient shimmer.
*/
class PitchShifter
{
public:
    PitchShifter();
    ~PitchShifter() = default;

    /**
     * Prepare the pitch shifter for processing
     * @param sampleRate The sample rate in Hz
     * @param maxBlockSize Maximum expected block size
     */
    void prepare(double sampleRate, int maxBlockSize);

    /**
     * Reset all internal state (clear buffers, reset grains)
     */
    void reset();

    /**
     * Process audio in-place (mono)
     * Call twice for stereo with slight offset for width
     * @param data Audio buffer to process
     * @param numSamples Number of samples to process
     */
    void process(float* data, int numSamples);

    /**
     * Process with separate input/output buffers (for feedback mixing)
     * @param input Input audio buffer
     * @param output Output audio buffer
     * @param numSamples Number of samples to process
     */
    void process(const float* input, float* output, int numSamples);

    /**
     * Set pitch shift amount in semitones
     * @param semitones Pitch shift amount (-12 to +24)
     */
    void setPitchSemitones(float semitones);

    /**
     * Get current pitch ratio (for display purposes)
     * @return Pitch ratio (1.0 = no shift, 2.0 = octave up)
     */
    float getPitchRatio() const { return pitchRatio; }

    /**
     * Set grain size in milliseconds
     * @param grainSizeMs Grain size (20-100ms, default 40ms)
     */
    void setGrainSize(float grainSizeMs);

    /**
     * Set timing randomization amount
     * @param randomMs Maximum random offset in ms (0-10ms, default 5ms)
     */
    void setTimingRandomization(float randomMs);

private:
    // Constants
    static constexpr int kNumGrains = 4;
    static constexpr float kDefaultGrainSizeMs = 40.0f;
    static constexpr float kMinGrainSizeMs = 20.0f;
    static constexpr float kMaxGrainSizeMs = 100.0f;
    static constexpr float kDefaultRandomMs = 5.0f;
    static constexpr float kBufferSizeMs = 200.0f; // 200ms circular buffer
    static constexpr int kWindowTableSize = 4096;

    /**
     * Individual grain state
     */
    struct Grain
    {
        double readPosition = 0.0;      // Fractional read position in circular buffer
        double windowPosition = 0.0;    // Position within the window (0 to 1)
        float grainPhase = 0.0f;        // Phase through the grain (0 to grainSamples)
        int grainSamples = 0;           // Total samples in this grain (with randomization)
        bool active = false;            // Is this grain currently producing audio?

        void reset()
        {
            readPosition = 0.0;
            windowPosition = 0.0;
            grainPhase = 0.0f;
            grainSamples = 0;
            active = false;
        }
    };

    /**
     * Initialize the Hann window lookup table
     */
    void initializeWindowTable();

    /**
     * Get windowed sample value using Hann window
     * @param windowPos Window position (0.0 to 1.0)
     * @return Window amplitude (0.0 to 1.0)
     */
    float getWindowValue(float windowPos) const;

    /**
     * Read a sample from the circular buffer with linear interpolation
     * @param position Fractional sample position
     * @return Interpolated sample value
     */
    float readFromBuffer(double position) const;

    /**
     * Write a sample to the circular buffer
     * @param sample Sample value to write
     */
    void writeToBuffer(float sample);

    /**
     * Trigger a new grain at the specified index
     * @param grainIndex Index of the grain to trigger
     */
    void triggerGrain(int grainIndex);

    /**
     * Process a single grain and return its output sample
     * @param grain Grain to process
     * @return Output sample from this grain
     */
    float processGrain(Grain& grain);

    /**
     * Generate a random timing offset for organic grain placement
     * @return Random offset in samples
     */
    int getRandomTimingOffset();

    // State
    std::array<Grain, kNumGrains> grains;
    std::vector<float> circularBuffer;
    std::array<float, kWindowTableSize> windowTable;

    // Parameters
    double sampleRate = 44100.0;
    float pitchRatio = 1.0f;
    float grainSizeMs = kDefaultGrainSizeMs;
    float timingRandomMs = kDefaultRandomMs;

    // Buffer management
    int bufferSize = 0;
    int writePosition = 0;

    // Grain scheduling
    int grainSizeSamples = 0;
    int grainSpacingSamples = 0; // Samples between grain triggers (grainSize / numGrains)
    int samplesUntilNextGrain = 0;
    int nextGrainIndex = 0;

    // Random number generator for timing randomization
    juce::Random random;

    // Smoothed pitch ratio for glitch-free parameter changes
    juce::SmoothedValue<float> smoothedPitchRatio;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PitchShifter)
};

} // namespace shimmerverb

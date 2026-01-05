/*
  ==============================================================================

    DiffusionNetwork.cpp
    ShimmerVerb - Lush Reverb Diffusion Network

    Implementation of the diffusion network reverb core.

  ==============================================================================
*/

#include "DiffusionNetwork.h"

namespace shimmerverb {

//==============================================================================
DiffusionNetwork::DiffusionNetwork()
{
    // Initialize FDN state to zero
    fdnState.fill(0.0f);
}

//==============================================================================
void DiffusionNetwork::prepare(double sampleRate, int maxBlockSize)
{
    currentSampleRate = sampleRate;
    this->maxBlockSize = maxBlockSize;

    // Calculate sample rate scaling factor (reference is 44100 Hz)
    const double sampleRateRatio = sampleRate / 44100.0;

    // Calculate maximum delay needed (for 200ms pre-delay + largest FDN delay + modulation)
    const int maxPreDelay = static_cast<int>(0.2 * sampleRate) + 100;
    const int maxFDNDelay = static_cast<int>(kFDNDelays[kNumFDNDelays - 1] * sampleRateRatio) + 100;
    const int maxAllpassDelay = static_cast<int>(kAllpassDelays[kNumAllpassStages - 1] * sampleRateRatio) + 10;

    // Prepare pre-delay lines
    preDelayL.prepare(maxPreDelay);
    preDelayR.prepare(maxPreDelay);

    // Scale and prepare allpass diffusers
    for (int i = 0; i < kNumAllpassStages; ++i)
    {
        scaledAllpassDelays[static_cast<size_t>(i)] =
            static_cast<int>(kAllpassDelays[static_cast<size_t>(i)] * sampleRateRatio);

        diffusersL[static_cast<size_t>(i)].prepare(maxAllpassDelay);
        diffusersR[static_cast<size_t>(i)].prepare(maxAllpassDelay);

        diffusersL[static_cast<size_t>(i)].setDelayTime(scaledAllpassDelays[static_cast<size_t>(i)]);
        diffusersR[static_cast<size_t>(i)].setDelayTime(scaledAllpassDelays[static_cast<size_t>(i)]);

        // Use moderate feedback for smooth diffusion
        diffusersL[static_cast<size_t>(i)].setFeedback(0.6f);
        diffusersR[static_cast<size_t>(i)].setFeedback(0.6f);
    }

    // Scale and prepare FDN delay lines
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        scaledFDNDelays[static_cast<size_t>(i)] =
            static_cast<float>(kFDNDelays[static_cast<size_t>(i)] * sampleRateRatio);

        // Add extra headroom for modulation
        fdnDelays[static_cast<size_t>(i)].prepare(maxFDNDelay);
        fdnDelays[static_cast<size_t>(i)].setDelay(scaledFDNDelays[static_cast<size_t>(i)]);
    }

    // Prepare LFOs with phase offsets for smooth, decorrelated modulation
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        fdnLFOs[static_cast<size_t>(i)].prepare(sampleRate);
        fdnLFOs[static_cast<size_t>(i)].setFrequency(modRate);
        // Distribute phases evenly across the cycle plus golden ratio offset for extra decorrelation
        const float phaseOffset = static_cast<float>(i) / static_cast<float>(kNumFDNDelays);
        const float goldenOffset = static_cast<float>(i) * 0.618034f; // Golden ratio
        fdnLFOs[static_cast<size_t>(i)].setPhase(std::fmod(phaseOffset + goldenOffset, 1.0f));
    }

    // Initialize damping filters
    updateDampingFilters();

    // Calculate initial feedback gain
    updateFeedbackGain();

    // Reset all state
    reset();
}

//==============================================================================
void DiffusionNetwork::reset()
{
    preDelayL.reset();
    preDelayR.reset();

    for (auto& diffuser : diffusersL)
        diffuser.reset();
    for (auto& diffuser : diffusersR)
        diffuser.reset();

    for (auto& delay : fdnDelays)
        delay.reset();

    for (auto& filter : fdnDamping)
        filter.reset();

    for (auto& lfo : fdnLFOs)
        lfo.reset();

    fdnState.fill(0.0f);
}

//==============================================================================
void DiffusionNetwork::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels < 2)
    {
        // Mono processing: duplicate to both channels internally
        auto* dataL = buffer.getWritePointer(0);

        for (int i = 0; i < numSamples; ++i)
        {
            float outL, outR;
            processMonoToStereo(dataL[i], dataL[i], outL, outR);
            // For mono output, sum to center
            dataL[i] = (outL + outR) * 0.5f;
        }
    }
    else
    {
        // Stereo processing
        auto* dataL = buffer.getWritePointer(0);
        auto* dataR = buffer.getWritePointer(1);

        for (int i = 0; i < numSamples; ++i)
        {
            float outL, outR;
            processMonoToStereo(dataL[i], dataR[i], outL, outR);
            dataL[i] = outL;
            dataR[i] = outR;
        }
    }
}

//==============================================================================
void DiffusionNetwork::processMonoToStereo(float inputL, float inputR, float& outputL, float& outputR)
{
    // 1. Pre-delay
    const float preDelayedL = preDelayL.process(inputL);
    const float preDelayedR = preDelayR.process(inputR);

    // 2. Input diffusion (4 allpass stages in series)
    float diffusedL = preDelayedL;
    float diffusedR = preDelayedR;

    for (int i = 0; i < kNumAllpassStages; ++i)
    {
        diffusedL = diffusersL[static_cast<size_t>(i)].process(diffusedL);
        diffusedR = diffusersR[static_cast<size_t>(i)].process(diffusedR);
    }

    // 3. FDN Processing
    //
    // The FDN takes the diffused input, mixes it into the delay network,
    // and produces output from tapped delay lines.
    //
    // Architecture:
    // - 8 delay lines with modulated delay times
    // - Hadamard matrix mixing for dense reflections
    // - One-pole lowpass damping on each line
    // - Feedback loop with decay control

    // Calculate new FDN inputs: mix diffused input with feedback
    std::array<float, kNumFDNDelays> fdnInputs;

    // Inject input into first 4 lines (L) and last 4 lines (R) for stereo decorrelation
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        float input = 0.0f;
        if (i < 4)
            input = diffusedL * 0.25f; // Distribute L to lines 0-3
        else
            input = diffusedR * 0.25f; // Distribute R to lines 4-7

        fdnInputs[static_cast<size_t>(i)] = input;
    }

    // Update modulated delay times
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        const float lfoValue = fdnLFOs[static_cast<size_t>(i)].process();
        const float modulatedDelay = scaledFDNDelays[static_cast<size_t>(i)] + lfoValue * modulationSamples;
        fdnDelays[static_cast<size_t>(i)].setDelay(modulatedDelay);
    }

    // Read from delay lines (previous state)
    std::array<float, kNumFDNDelays> delayOutputs;
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        delayOutputs[static_cast<size_t>(i)] = fdnState[static_cast<size_t>(i)];
    }

    // Apply Hadamard mixing matrix
    // H8 normalized by 1/sqrt(8)
    // Using the recursive definition: H(2n) = [H(n) H(n); H(n) -H(n)]
    std::array<float, kNumFDNDelays> mixed;

    // Efficient Hadamard transform using butterfly operations
    // This is more efficient than explicit matrix multiplication
    std::array<float, kNumFDNDelays> temp = delayOutputs;

    // Stage 1: pairs
    for (int i = 0; i < kNumFDNDelays; i += 2)
    {
        const float a = temp[static_cast<size_t>(i)];
        const float b = temp[static_cast<size_t>(i + 1)];
        temp[static_cast<size_t>(i)] = a + b;
        temp[static_cast<size_t>(i + 1)] = a - b;
    }

    // Stage 2: groups of 4
    for (int i = 0; i < kNumFDNDelays; i += 4)
    {
        const float a = temp[static_cast<size_t>(i)];
        const float b = temp[static_cast<size_t>(i + 2)];
        temp[static_cast<size_t>(i)] = a + b;
        temp[static_cast<size_t>(i + 2)] = a - b;

        const float c = temp[static_cast<size_t>(i + 1)];
        const float d = temp[static_cast<size_t>(i + 3)];
        temp[static_cast<size_t>(i + 1)] = c + d;
        temp[static_cast<size_t>(i + 3)] = c - d;
    }

    // Stage 3: groups of 8
    for (int i = 0; i < 4; ++i)
    {
        const float a = temp[static_cast<size_t>(i)];
        const float b = temp[static_cast<size_t>(i + 4)];
        mixed[static_cast<size_t>(i)] = (a + b) * kHadamardScale;
        mixed[static_cast<size_t>(i + 4)] = (a - b) * kHadamardScale;
    }

    // Process through delay lines with damping and feedback
    for (int i = 0; i < kNumFDNDelays; ++i)
    {
        // Add input to mixed feedback
        float toDelay = fdnInputs[static_cast<size_t>(i)] + mixed[static_cast<size_t>(i)] * feedbackGain;

        // Apply damping filter
        toDelay = fdnDamping[static_cast<size_t>(i)].process(toDelay);

        // Soft clip to prevent runaway feedback (gentle saturation)
        toDelay = std::tanh(toDelay);

        // Write to delay and read for next iteration
        fdnState[static_cast<size_t>(i)] = fdnDelays[static_cast<size_t>(i)].process(toDelay);
    }

    // 4. Output tap mixing
    // Create stereo output from FDN with decorrelation
    // Use different combinations of delay line outputs for L and R

    // Left output: lines 0, 2, 4, 6 (even)
    float sumL = fdnState[0] + fdnState[2] + fdnState[4] + fdnState[6];

    // Right output: lines 1, 3, 5, 7 (odd)
    float sumR = fdnState[1] + fdnState[3] + fdnState[5] + fdnState[7];

    // Scale output to reasonable level
    sumL *= 0.4f;
    sumR *= 0.4f;

    // Apply width control (0 = mono, 1 = full stereo)
    const float widthNorm = stereoWidth * 0.01f;
    const float mid = (sumL + sumR) * 0.5f;
    const float side = (sumL - sumR) * 0.5f;

    outputL = mid + side * widthNorm;
    outputR = mid - side * widthNorm;
}

//==============================================================================
void DiffusionNetwork::setDecay(float decaySeconds)
{
    decayTime = juce::jlimit(0.1f, 10.0f, decaySeconds);
    updateFeedbackGain();
}

void DiffusionNetwork::setDamping(float dampingPercent)
{
    dampingAmount = juce::jlimit(0.0f, 100.0f, dampingPercent);
    updateDampingFilters();
}

void DiffusionNetwork::setModDepth(float depthPercent)
{
    modDepth = juce::jlimit(0.0f, 100.0f, depthPercent);
    // Map 0-100% to 0-5 samples of modulation
    modulationSamples = modDepth * 0.05f;
}

void DiffusionNetwork::setModRate(float rateHz)
{
    modRate = juce::jlimit(0.1f, 5.0f, rateHz);
    for (auto& lfo : fdnLFOs)
        lfo.setFrequency(modRate);
}

void DiffusionNetwork::setPreDelay(float delayMs)
{
    preDelayTime = juce::jlimit(0.0f, 200.0f, delayMs);
    const float delaySamples = preDelayTime * 0.001f * static_cast<float>(currentSampleRate);
    preDelayL.setDelay(std::max(1.0f, delaySamples));
    preDelayR.setDelay(std::max(1.0f, delaySamples));
}

void DiffusionNetwork::setWidth(float widthPercent)
{
    stereoWidth = juce::jlimit(0.0f, 100.0f, widthPercent);
}

//==============================================================================
void DiffusionNetwork::updateDampingFilters()
{
    // Map damping 0-100% to cutoff frequency
    // 0% damping = 20kHz (bright), 100% damping = 500Hz (very dark)
    // Use exponential mapping for perceptually linear control
    const float dampNorm = dampingAmount * 0.01f;
    dampingCutoff = 20000.0f * std::pow(0.025f, dampNorm); // Maps to 20000Hz - 500Hz

    for (auto& filter : fdnDamping)
        filter.setCutoffFrequency(dampingCutoff, static_cast<float>(currentSampleRate));
}

void DiffusionNetwork::updateFeedbackGain()
{
    // Calculate feedback gain to achieve desired RT60 decay time
    // Using the average delay time of the FDN
    float avgDelay = 0.0f;
    for (int i = 0; i < kNumFDNDelays; ++i)
        avgDelay += scaledFDNDelays[static_cast<size_t>(i)];
    avgDelay /= static_cast<float>(kNumFDNDelays);

    feedbackGain = calculateFeedbackGain(decayTime, avgDelay);
}

float DiffusionNetwork::calculateFeedbackGain(float decaySeconds, float delaySamples) const
{
    // RT60 is the time for signal to decay by 60dB
    // For a feedback delay network: RT60 = (delay * numLoops) / -ln(g)
    // Solving for g: g = 10^(-3 * delay / (sampleRate * RT60))
    //
    // Simplified: g = exp(-6.91 * delay / (sampleRate * RT60))
    // where 6.91 = ln(10^3) for 60dB decay

    if (decaySeconds <= 0.0f || delaySamples <= 0.0f)
        return 0.0f;

    const float delaySeconds = delaySamples / static_cast<float>(currentSampleRate);
    const float loopGain = std::exp(-6.91f * delaySeconds / decaySeconds);

    // Clamp to safe range (avoid infinite reverb or instability)
    return juce::jlimit(0.0f, 0.99f, loopGain);
}

} // namespace shimmerverb

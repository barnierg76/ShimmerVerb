#pragma once

#include <JuceHeader.h>
#include "UIHelpers.h"

//==============================================================================
/**
 * WaveformDisplay - Displays stereo audio waveform with organic, flowing visualization.
 *
 * Features:
 * - Ring buffer storage for recent samples
 * - Gradient coloring from accentBlue to accentCyan
 * - Soft glow effect behind the waveform
 * - Smooth cubic interpolation for drawing
 * - Glow intensity responds to signal level (optionally to wetness)
 */
class WaveformDisplay : public juce::Component
{
public:
    //==============================================================================
    // Constructor / Destructor
    //==============================================================================

    WaveformDisplay();
    ~WaveformDisplay() override;

    //==============================================================================
    // Audio Input
    //==============================================================================

    /** Push stereo samples into the display buffer (call from audio thread). */
    void pushSamples(const float* leftChannel, const float* rightChannel, int numSamples);

    /** Set the wet/dry mix for glow intensity modulation (0.0 - 1.0). */
    void setWetness(float wetAmount);

    //==============================================================================
    // Configuration
    //==============================================================================

    /** Set the number of samples visible in the display (resolution). */
    void setDisplaySamples(int numSamples);

    /** Get the current number of display samples. */
    int getDisplaySamples() const { return displaySamples; }

    /** Set the glow intensity multiplier (0.0 - 1.0). */
    void setGlowIntensity(float intensity) { glowIntensity = juce::jlimit(0.0f, 1.0f, intensity); }

    /** Set the waveform line thickness. */
    void setLineThickness(float thickness) { lineThickness = juce::jmax(0.5f, thickness); }

    /** Enable/disable stereo display (shows both channels). */
    void setStereoDisplay(bool stereo) { showStereo = stereo; }

    /** Enable/disable glow responding to wetness parameter. */
    void setGlowRespondsToWetness(bool responds) { glowRespondsToWetness = responds; }

protected:
    //==============================================================================
    // Component Overrides
    //==============================================================================

    void paint(juce::Graphics& g) override;

private:
    //==============================================================================
    // Internal Drawing Methods
    //==============================================================================

    void drawWaveform(juce::Graphics& g, juce::Rectangle<float> bounds,
                      const std::vector<float>& samples, bool isRightChannel);
    void drawGlowBehindPath(juce::Graphics& g, const juce::Path& path, juce::Colour colour);
    juce::Path createSmoothWaveformPath(juce::Rectangle<float> bounds,
                                         const std::vector<float>& samples);

    //==============================================================================
    // Sample Buffer (Lock-Free)
    //==============================================================================

    static constexpr int maxBufferSize = 4096;

    juce::AbstractFifo fifo { maxBufferSize };
    std::array<float, maxBufferSize> leftBuffer;
    std::array<float, maxBufferSize> rightBuffer;

    // Display buffer (copied during paint preparation)
    std::vector<float> leftDisplaySamples;
    std::vector<float> rightDisplaySamples;
    int displaySamples = 1024;  // Higher resolution for better waveform detail

    //==============================================================================
    // Configuration
    //==============================================================================

    float glowIntensity = 0.7f;
    float lineThickness = 2.0f;
    bool showStereo = true;
    bool glowRespondsToWetness = true;
    std::atomic<float> wetness { 0.5f };
    std::atomic<float> currentLevel { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};

//==============================================================================
/**
 * SpectrumDisplay - Real-time FFT spectrum analyzer with organic visualization.
 *
 * Features:
 * - Real-time FFT analysis using JUCE's FFT class
 * - Logarithmic frequency scaling
 * - Organic blob/bar visualization
 * - Smooth decay for falling peaks
 * - Gradient coloring matching the organic aesthetic
 */
class SpectrumDisplay : public juce::Component
{
public:
    //==============================================================================
    // Display Styles
    //==============================================================================

    enum class Style
    {
        Bars,       // Traditional vertical bars
        Blobs,      // Organic blob shapes
        Line        // Smooth line with fill
    };

    //==============================================================================
    // Constructor / Destructor
    //==============================================================================

    SpectrumDisplay();
    ~SpectrumDisplay() override;

    //==============================================================================
    // Audio Input
    //==============================================================================

    /** Push mono samples for FFT analysis (call from audio thread). */
    void pushSamples(const float* samples, int numSamples);

    /** Set the sample rate for accurate frequency display. */
    void setSampleRate(double sampleRate);

    //==============================================================================
    // Configuration
    //==============================================================================

    /** Set the display style. */
    void setStyle(Style newStyle) { style = newStyle; }

    /** Get the current display style. */
    Style getStyle() const { return style; }

    /** Set the number of frequency bands to display. */
    void setNumBands(int bands);

    /** Set the peak decay rate (0.0 - 1.0, higher = slower decay). */
    void setDecayRate(float rate) { decayRate = juce::jlimit(0.0f, 0.99f, rate); }

    /** Set the glow intensity multiplier (0.0 - 1.0). */
    void setGlowIntensity(float intensity) { glowIntensity = juce::jlimit(0.0f, 1.0f, intensity); }

    /** Set minimum displayed frequency (Hz). */
    void setMinFrequency(float freq) { minFrequency = juce::jmax(20.0f, freq); }

    /** Set maximum displayed frequency (Hz). */
    void setMaxFrequency(float freq) { maxFrequency = juce::jmin(20000.0f, freq); }

protected:
    //==============================================================================
    // Component Overrides
    //==============================================================================

    void paint(juce::Graphics& g) override;

private:
    //==============================================================================
    // Internal Methods
    //==============================================================================

    void processFFT();
    void drawBarsStyle(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawBlobsStyle(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawLineStyle(juce::Graphics& g, juce::Rectangle<float> bounds);
    float frequencyToX(float frequency, float width) const;
    juce::Colour getColourForBand(int band, int totalBands, float level);

    //==============================================================================
    // FFT Configuration
    //==============================================================================

    static constexpr int fftOrder = 11;             // 2048 point FFT
    static constexpr int fftSize = 1 << fftOrder;   // 2048

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };

    //==============================================================================
    // Buffers
    //==============================================================================

    std::array<float, fftSize * 2> fftData;
    juce::AbstractFifo fifo { fftSize };
    std::array<float, fftSize> inputBuffer;
    int inputBufferIndex = 0;

    std::atomic<bool> fftDataReady { false };

    // Spectrum data
    std::vector<float> spectrumData;
    std::vector<float> smoothedSpectrum;
    std::vector<float> peakSpectrum;
    int numBands = 64;

    //==============================================================================
    // Configuration
    //==============================================================================

    Style style = Style::Blobs;
    float decayRate = 0.85f;
    float glowIntensity = 0.6f;
    float minFrequency = 20.0f;
    float maxFrequency = 20000.0f;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectrumDisplay)
};

//==============================================================================
/**
 * AudioVisualizer - Combined visualizer component with timer-based updates.
 *
 * Features:
 * - Combines WaveformDisplay and SpectrumDisplay
 * - Timer-based repaint at configurable fps (30-60)
 * - Thread-safe pushSamples() method for audio thread
 * - Layout options for different display arrangements
 */
class AudioVisualizer : public juce::Component,
                        private juce::Timer
{
public:
    //==============================================================================
    // Layout Modes
    //==============================================================================

    enum class Layout
    {
        WaveformOnly,       // Only waveform display
        SpectrumOnly,       // Only spectrum display
        Stacked,            // Waveform on top, spectrum below
        SideBySide,         // Waveform left, spectrum right
        Overlay             // Spectrum overlay on waveform
    };

    //==============================================================================
    // Constructor / Destructor
    //==============================================================================

    AudioVisualizer();
    ~AudioVisualizer() override;

    //==============================================================================
    // Audio Input (Thread-Safe)
    //==============================================================================

    /** Push stereo samples into the visualizer (call from audio thread). */
    void pushSamples(const float* leftChannel, const float* rightChannel, int numSamples);

    /** Set the sample rate for spectrum frequency display. */
    void setSampleRate(double sampleRate);

    /** Set the wet/dry mix for glow intensity modulation (0.0 - 1.0). */
    void setWetness(float wetAmount);

    //==============================================================================
    // Configuration
    //==============================================================================

    /** Set the layout mode. */
    void setLayout(Layout newLayout);

    /** Get the current layout mode. */
    Layout getLayout() const { return layout; }

    /** Set the refresh rate in frames per second (30-60). */
    void setRefreshRate(int fps);

    /** Get the current refresh rate. */
    int getRefreshRate() const { return refreshRate; }

    /** Get access to the waveform display for configuration. */
    WaveformDisplay& getWaveformDisplay() { return waveformDisplay; }

    /** Get access to the spectrum display for configuration. */
    SpectrumDisplay& getSpectrumDisplay() { return spectrumDisplay; }

    /** Enable or disable the visualizer animation. */
    void setEnabled(bool enabled);

    /** Check if the visualizer is enabled. */
    bool isVisualizerEnabled() const { return visualizerEnabled; }

protected:
    //==============================================================================
    // Component Overrides
    //==============================================================================

    void paint(juce::Graphics& g) override;
    void resized() override;

    //==============================================================================
    // Timer Callback
    //==============================================================================

    void timerCallback() override;

private:
    //==============================================================================
    // Child Components
    //==============================================================================

    WaveformDisplay waveformDisplay;
    SpectrumDisplay spectrumDisplay;

    //==============================================================================
    // Configuration
    //==============================================================================

    Layout layout = Layout::Stacked;
    int refreshRate = 30;
    bool visualizerEnabled = true;

    //==============================================================================
    // Animation Timing
    //==============================================================================

    float animationPhase = 0.0f;
    juce::uint32 lastUpdateTime = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioVisualizer)
};

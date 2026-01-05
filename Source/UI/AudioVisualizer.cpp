#include "AudioVisualizer.h"

//==============================================================================
// WaveformDisplay Implementation
//==============================================================================

WaveformDisplay::WaveformDisplay()
{
    leftBuffer.fill(0.0f);
    rightBuffer.fill(0.0f);
    leftDisplaySamples.resize(displaySamples, 0.0f);
    rightDisplaySamples.resize(displaySamples, 0.0f);
}

WaveformDisplay::~WaveformDisplay()
{
}

void WaveformDisplay::pushSamples(const float* leftChannel, const float* rightChannel, int numSamples)
{
    // Lock-free write to ring buffer
    int start1, size1, start2, size2;
    fifo.prepareToWrite(numSamples, start1, size1, start2, size2);

    if (size1 > 0)
    {
        for (int i = 0; i < size1; ++i)
        {
            leftBuffer[start1 + i] = leftChannel[i];
            rightBuffer[start1 + i] = rightChannel != nullptr ? rightChannel[i] : leftChannel[i];
        }
    }

    if (size2 > 0)
    {
        for (int i = 0; i < size2; ++i)
        {
            leftBuffer[start2 + i] = leftChannel[size1 + i];
            rightBuffer[start2 + i] = rightChannel != nullptr ? rightChannel[size1 + i] : leftChannel[size1 + i];
        }
    }

    fifo.finishedWrite(size1 + size2);

    // Update current level for glow
    float maxLevel = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        maxLevel = juce::jmax(maxLevel, std::abs(leftChannel[i]));
        if (rightChannel != nullptr)
            maxLevel = juce::jmax(maxLevel, std::abs(rightChannel[i]));
    }
    currentLevel.store(maxLevel);
}

void WaveformDisplay::setWetness(float wetAmount)
{
    wetness.store(juce::jlimit(0.0f, 1.0f, wetAmount));
}

void WaveformDisplay::setDisplaySamples(int numSamples)
{
    displaySamples = juce::jlimit(64, maxBufferSize, numSamples);
    leftDisplaySamples.resize(displaySamples, 0.0f);
    rightDisplaySamples.resize(displaySamples, 0.0f);
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);

    // Draw dark background with subtle gradient
    juce::ColourGradient bgGradient(
        UIHelpers::Colors::bgDark,
        bounds.getTopLeft(),
        UIHelpers::Colors::bgMid.darker(0.5f),
        bounds.getBottomRight(),
        false
    );
    g.setGradientFill(bgGradient);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Draw subtle border
    g.setColour(UIHelpers::Colors::accentBlue.withAlpha(0.2f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    // Read ALL available samples from ring buffer, then downsample with peak detection
    int available = fifo.getNumReady();

    if (available > 0)
    {
        // Read all available samples
        int start1, size1, start2, size2;
        fifo.prepareToRead(available, start1, size1, start2, size2);

        // Temporary buffer for all samples
        std::vector<float> tempLeft(static_cast<size_t>(available));
        std::vector<float> tempRight(static_cast<size_t>(available));

        int srcIndex = 0;
        for (int i = 0; i < size1; ++i, ++srcIndex)
        {
            tempLeft[static_cast<size_t>(srcIndex)] = leftBuffer[static_cast<size_t>(start1 + i)];
            tempRight[static_cast<size_t>(srcIndex)] = rightBuffer[static_cast<size_t>(start1 + i)];
        }
        for (int i = 0; i < size2; ++i, ++srcIndex)
        {
            tempLeft[static_cast<size_t>(srcIndex)] = leftBuffer[static_cast<size_t>(start2 + i)];
            tempRight[static_cast<size_t>(srcIndex)] = rightBuffer[static_cast<size_t>(start2 + i)];
        }

        fifo.finishedRead(size1 + size2);

        // Downsample with peak detection to preserve high-frequency transients
        if (available >= displaySamples)
        {
            float samplesPerBin = static_cast<float>(available) / static_cast<float>(displaySamples);

            for (int i = 0; i < displaySamples; ++i)
            {
                int binStart = static_cast<int>(static_cast<float>(i) * samplesPerBin);
                int binEnd = static_cast<int>(static_cast<float>(i + 1) * samplesPerBin);
                binEnd = juce::jmin(binEnd, available);

                // Find max absolute value in this bin (peak detection)
                float maxL = 0.0f, maxR = 0.0f;
                float signL = 1.0f, signR = 1.0f;

                for (int j = binStart; j < binEnd; ++j)
                {
                    float absL = std::abs(tempLeft[static_cast<size_t>(j)]);
                    float absR = std::abs(tempRight[static_cast<size_t>(j)]);

                    if (absL > maxL)
                    {
                        maxL = absL;
                        signL = tempLeft[static_cast<size_t>(j)] >= 0 ? 1.0f : -1.0f;
                    }
                    if (absR > maxR)
                    {
                        maxR = absR;
                        signR = tempRight[static_cast<size_t>(j)] >= 0 ? 1.0f : -1.0f;
                    }
                }

                leftDisplaySamples[static_cast<size_t>(i)] = maxL * signL;
                rightDisplaySamples[static_cast<size_t>(i)] = maxR * signR;
            }
        }
        else
        {
            // Not enough samples - copy directly and zero-pad
            for (int i = 0; i < available; ++i)
            {
                leftDisplaySamples[static_cast<size_t>(i)] = tempLeft[static_cast<size_t>(i)];
                rightDisplaySamples[static_cast<size_t>(i)] = tempRight[static_cast<size_t>(i)];
            }
            for (int i = available; i < displaySamples; ++i)
            {
                leftDisplaySamples[static_cast<size_t>(i)] = 0.0f;
                rightDisplaySamples[static_cast<size_t>(i)] = 0.0f;
            }
        }
    }

    // Calculate waveform bounds
    auto waveformBounds = bounds.reduced(8.0f);

    if (showStereo)
    {
        // Split into top (left) and bottom (right)
        auto leftBounds = waveformBounds.removeFromTop(waveformBounds.getHeight() * 0.5f).reduced(0.0f, 2.0f);
        auto rightBounds = waveformBounds.reduced(0.0f, 2.0f);

        drawWaveform(g, leftBounds, leftDisplaySamples, false);
        drawWaveform(g, rightBounds, rightDisplaySamples, true);
    }
    else
    {
        // Mono display - average channels
        std::vector<float> monoSamples(displaySamples);
        for (int i = 0; i < displaySamples; ++i)
        {
            monoSamples[i] = (leftDisplaySamples[i] + rightDisplaySamples[i]) * 0.5f;
        }
        drawWaveform(g, waveformBounds, monoSamples, false);
    }
}

void WaveformDisplay::drawWaveform(juce::Graphics& g, juce::Rectangle<float> bounds,
                                    const std::vector<float>& samples, bool isRightChannel)
{
    if (samples.empty() || bounds.isEmpty())
        return;

    // Create smooth waveform path
    juce::Path waveformPath = createSmoothWaveformPath(bounds, samples);

    // Calculate glow intensity based on level and wetness
    float level = currentLevel.load();
    float wet = wetness.load();
    float effectiveGlow = glowIntensity * level;

    if (glowRespondsToWetness)
    {
        effectiveGlow *= (0.5f + 0.5f * wet);
    }

    // Draw glow effect behind waveform
    if (effectiveGlow > 0.01f)
    {
        juce::Colour glowColour = isRightChannel
            ? UIHelpers::Colors::accentCyan
            : UIHelpers::Colors::accentBlue;

        drawGlowBehindPath(g, waveformPath, glowColour.withAlpha(effectiveGlow * 0.5f));
    }

    // Create gradient for waveform line
    juce::ColourGradient waveGradient(
        UIHelpers::Colors::accentBlue,
        bounds.getTopLeft(),
        UIHelpers::Colors::accentCyan,
        bounds.getTopRight(),
        false
    );

    g.setGradientFill(waveGradient);
    g.strokePath(waveformPath, juce::PathStrokeType(
        lineThickness,
        juce::PathStrokeType::curved,
        juce::PathStrokeType::rounded
    ));

    // Draw subtle fill beneath the waveform
    juce::Path fillPath(waveformPath);
    float centerY = bounds.getCentreY();

    // Close the path to create fill area
    fillPath.lineTo(bounds.getRight(), centerY);
    fillPath.lineTo(bounds.getX(), centerY);
    fillPath.closeSubPath();

    juce::ColourGradient fillGradient(
        UIHelpers::Colors::accentBlue.withAlpha(0.1f),
        bounds.getCentreX(), bounds.getCentreY() - bounds.getHeight() * 0.3f,
        UIHelpers::Colors::accentCyan.withAlpha(0.02f),
        bounds.getCentreX(), bounds.getCentreY(),
        false
    );

    g.setGradientFill(fillGradient);
    g.fillPath(fillPath);
}

void WaveformDisplay::drawGlowBehindPath(juce::Graphics& g, const juce::Path& path, juce::Colour colour)
{
    // Use UIHelpers glow function for consistency
    UIHelpers::drawGlow(g, path, colour, lineThickness * 4.0f, 1.0f);
}

juce::Path WaveformDisplay::createSmoothWaveformPath(juce::Rectangle<float> bounds,
                                                      const std::vector<float>& samples)
{
    juce::Path path;

    if (samples.empty())
        return path;

    const float width = bounds.getWidth();
    const float height = bounds.getHeight();
    const float centerY = bounds.getCentreY();
    const float amplitude = height * 0.45f;  // Leave some margin

    const int numSamples = static_cast<int>(samples.size());
    const float xStep = width / static_cast<float>(numSamples - 1);

    // Generate points - minimal smoothing to preserve detail
    std::vector<juce::Point<float>> points;
    points.reserve(numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        float x = bounds.getX() + xStep * static_cast<float>(i);

        // Use sample directly - no smoothing to preserve high frequency detail
        float sample = samples[static_cast<size_t>(i)];

        float y = centerY - sample * amplitude;
        y = juce::jlimit(bounds.getY(), bounds.getBottom(), y);

        points.push_back({ x, y });
    }

    if (points.empty())
        return path;

    // Use simple line-to for accurate waveform representation (no spline smoothing)
    path.startNewSubPath(points[0]);

    for (size_t i = 1; i < points.size(); ++i)
    {
        path.lineTo(points[i]);
    }

    return path;
}

//==============================================================================
// SpectrumDisplay Implementation
//==============================================================================

SpectrumDisplay::SpectrumDisplay()
{
    fftData.fill(0.0f);
    inputBuffer.fill(0.0f);
    spectrumData.resize(numBands, 0.0f);
    smoothedSpectrum.resize(numBands, 0.0f);
    peakSpectrum.resize(numBands, 0.0f);
}

SpectrumDisplay::~SpectrumDisplay()
{
}

void SpectrumDisplay::pushSamples(const float* samples, int numSamples)
{
    // Accumulate samples for FFT
    for (int i = 0; i < numSamples; ++i)
    {
        inputBuffer[inputBufferIndex++] = samples[i];

        if (inputBufferIndex >= fftSize)
        {
            // Copy to FFT data buffer and perform FFT
            std::copy(inputBuffer.begin(), inputBuffer.end(), fftData.begin());

            // Apply window function
            window.multiplyWithWindowingTable(fftData.data(), fftSize);

            // Perform FFT
            fft.performFrequencyOnlyForwardTransform(fftData.data());

            fftDataReady.store(true);
            inputBufferIndex = 0;
        }
    }
}

void SpectrumDisplay::setSampleRate(double sampleRate)
{
    currentSampleRate = sampleRate;
}

void SpectrumDisplay::setNumBands(int bands)
{
    numBands = juce::jlimit(8, 256, bands);
    spectrumData.resize(numBands, 0.0f);
    smoothedSpectrum.resize(numBands, 0.0f);
    peakSpectrum.resize(numBands, 0.0f);
}

void SpectrumDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);

    // Draw dark background
    juce::ColourGradient bgGradient(
        UIHelpers::Colors::bgDark,
        bounds.getTopLeft(),
        UIHelpers::Colors::bgMid.darker(0.5f),
        bounds.getBottomRight(),
        false
    );
    g.setGradientFill(bgGradient);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Draw subtle border
    g.setColour(UIHelpers::Colors::accentPink.withAlpha(0.2f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    // Process FFT data if ready
    processFFT();

    // Draw spectrum
    auto spectrumBounds = bounds.reduced(8.0f);

    switch (style)
    {
        case Style::Bars:
            drawBarsStyle(g, spectrumBounds);
            break;
        case Style::Blobs:
            drawBlobsStyle(g, spectrumBounds);
            break;
        case Style::Line:
            drawLineStyle(g, spectrumBounds);
            break;
    }
}

void SpectrumDisplay::processFFT()
{
    if (!fftDataReady.exchange(false))
    {
        // Apply decay to smoothed values
        for (int i = 0; i < numBands; ++i)
        {
            smoothedSpectrum[i] *= decayRate;
            peakSpectrum[i] = juce::jmax(peakSpectrum[i] * 0.98f, smoothedSpectrum[i]);
        }
        return;
    }

    // Calculate band levels with logarithmic frequency scaling
    const float nyquist = static_cast<float>(currentSampleRate) * 0.5f;
    const int halfFFTSize = fftSize / 2;

    for (int band = 0; band < numBands; ++band)
    {
        // Calculate frequency range for this band (logarithmic scaling)
        float bandRatio = static_cast<float>(band) / static_cast<float>(numBands);
        float nextBandRatio = static_cast<float>(band + 1) / static_cast<float>(numBands);

        float freqLow = minFrequency * std::pow(maxFrequency / minFrequency, bandRatio);
        float freqHigh = minFrequency * std::pow(maxFrequency / minFrequency, nextBandRatio);

        // Convert frequencies to bin indices
        int binLow = static_cast<int>(freqLow / nyquist * halfFFTSize);
        int binHigh = static_cast<int>(freqHigh / nyquist * halfFFTSize);

        binLow = juce::jlimit(0, halfFFTSize - 1, binLow);
        binHigh = juce::jlimit(binLow + 1, halfFFTSize, binHigh);

        // Average the bins in this frequency range
        float sum = 0.0f;
        int count = 0;

        for (int bin = binLow; bin < binHigh; ++bin)
        {
            sum += fftData[bin];
            ++count;
        }

        float level = (count > 0) ? sum / static_cast<float>(count) : 0.0f;

        // Convert to dB and normalize
        level = juce::jlimit(0.0f, 1.0f, level / static_cast<float>(fftSize) * 4.0f);

        // Apply smoothing
        spectrumData[band] = level;
        smoothedSpectrum[band] = juce::jmax(smoothedSpectrum[band] * decayRate, level);
        peakSpectrum[band] = juce::jmax(peakSpectrum[band] * 0.98f, smoothedSpectrum[band]);
    }
}

void SpectrumDisplay::drawBarsStyle(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const float barWidth = bounds.getWidth() / static_cast<float>(numBands);
    const float gap = barWidth * 0.15f;
    const float actualBarWidth = barWidth - gap;
    const float maxHeight = bounds.getHeight();

    for (int band = 0; band < numBands; ++band)
    {
        float x = bounds.getX() + barWidth * static_cast<float>(band) + gap * 0.5f;
        float level = smoothedSpectrum[band];
        float barHeight = level * maxHeight;

        if (barHeight < 2.0f)
            barHeight = 2.0f;

        juce::Rectangle<float> barBounds(
            x,
            bounds.getBottom() - barHeight,
            actualBarWidth,
            barHeight
        );

        // Get colour for this band
        juce::Colour barColour = getColourForBand(band, numBands, level);

        // Draw glow behind bar
        if (glowIntensity > 0.01f && level > 0.1f)
        {
            UIHelpers::drawRadialGlow(
                g,
                barBounds.getCentre(),
                actualBarWidth * 1.5f,
                barColour,
                level * glowIntensity * 0.5f
            );
        }

        // Draw bar with gradient
        juce::ColourGradient barGradient(
            barColour,
            barBounds.getBottomLeft(),
            barColour.darker(0.3f),
            barBounds.getTopLeft(),
            false
        );
        g.setGradientFill(barGradient);
        g.fillRoundedRectangle(barBounds, 2.0f);

        // Draw peak indicator
        float peakY = bounds.getBottom() - peakSpectrum[band] * maxHeight;
        if (peakSpectrum[band] > level + 0.01f)
        {
            g.setColour(barColour.brighter(0.3f));
            g.fillRoundedRectangle(x, peakY - 2.0f, actualBarWidth, 3.0f, 1.0f);
        }
    }
}

void SpectrumDisplay::drawBlobsStyle(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const float blobWidth = bounds.getWidth() / static_cast<float>(numBands);
    const float maxHeight = bounds.getHeight() * 0.9f;

    for (int band = 0; band < numBands; ++band)
    {
        float level = smoothedSpectrum[band];

        if (level < 0.02f)
            continue;

        float x = bounds.getX() + blobWidth * (static_cast<float>(band) + 0.5f);
        float blobHeight = level * maxHeight;
        float blobWidthActual = blobWidth * (0.6f + level * 0.4f);

        juce::Rectangle<float> blobBounds(
            x - blobWidthActual * 0.5f,
            bounds.getBottom() - blobHeight,
            blobWidthActual,
            blobHeight
        );

        // Get colour for this band
        juce::Colour blobColour = getColourForBand(band, numBands, level);

        // Create organic blob path
        float irregularity = 0.08f + level * 0.05f;
        float phase = static_cast<float>(band) * 0.5f;
        juce::Path blobPath = UIHelpers::createBlobPath(blobBounds, irregularity, phase, 16);

        // Draw glow behind blob
        if (glowIntensity > 0.01f && level > 0.1f)
        {
            UIHelpers::drawGlow(
                g,
                blobPath,
                blobColour,
                blobWidthActual * 0.5f,
                level * glowIntensity
            );
        }

        // Draw blob with gradient
        juce::ColourGradient blobGradient(
            blobColour,
            blobBounds.getCentre(),
            blobColour.darker(0.4f),
            blobBounds.getBottomLeft(),
            true
        );
        g.setGradientFill(blobGradient);
        g.fillPath(blobPath);

        // Draw subtle highlight
        g.setColour(blobColour.brighter(0.2f).withAlpha(0.3f));
        g.strokePath(blobPath, juce::PathStrokeType(1.0f));
    }
}

void SpectrumDisplay::drawLineStyle(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    if (smoothedSpectrum.empty())
        return;

    const float maxHeight = bounds.getHeight();
    const float xStep = bounds.getWidth() / static_cast<float>(numBands - 1);

    // Create smooth path through spectrum points
    std::vector<juce::Point<float>> points;
    points.reserve(numBands);

    for (int band = 0; band < numBands; ++band)
    {
        float x = bounds.getX() + xStep * static_cast<float>(band);
        float y = bounds.getBottom() - smoothedSpectrum[band] * maxHeight;
        points.push_back({ x, y });
    }

    // Create path using Catmull-Rom spline
    juce::Path spectrumPath;
    spectrumPath.startNewSubPath(points[0]);

    for (size_t i = 0; i < points.size() - 1; ++i)
    {
        auto p0 = (i > 0) ? points[i - 1] : points[i];
        auto p1 = points[i];
        auto p2 = points[i + 1];
        auto p3 = (i + 2 < points.size()) ? points[i + 2] : points[i + 1];

        float tension = 0.5f;

        juce::Point<float> cp1(
            p1.x + (p2.x - p0.x) * tension / 3.0f,
            p1.y + (p2.y - p0.y) * tension / 3.0f
        );

        juce::Point<float> cp2(
            p2.x - (p3.x - p1.x) * tension / 3.0f,
            p2.y - (p3.y - p1.y) * tension / 3.0f
        );

        spectrumPath.cubicTo(cp1, cp2, p2);
    }

    // Calculate average level for glow
    float avgLevel = 0.0f;
    for (const auto& level : smoothedSpectrum)
        avgLevel += level;
    avgLevel /= static_cast<float>(numBands);

    // Draw glow behind line
    if (glowIntensity > 0.01f && avgLevel > 0.05f)
    {
        UIHelpers::drawGlow(g, spectrumPath, UIHelpers::Colors::accentPink,
                           6.0f, avgLevel * glowIntensity);
    }

    // Draw spectrum line with gradient
    juce::ColourGradient lineGradient(
        UIHelpers::Colors::accentBlue,
        bounds.getTopLeft(),
        UIHelpers::Colors::accentPink,
        bounds.getTopRight(),
        false
    );

    g.setGradientFill(lineGradient);
    g.strokePath(spectrumPath, juce::PathStrokeType(
        2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Create fill path
    juce::Path fillPath(spectrumPath);
    fillPath.lineTo(bounds.getRight(), bounds.getBottom());
    fillPath.lineTo(bounds.getX(), bounds.getBottom());
    fillPath.closeSubPath();

    juce::ColourGradient fillGradient(
        UIHelpers::Colors::accentPink.withAlpha(0.15f),
        bounds.getCentreX(), bounds.getY(),
        UIHelpers::Colors::accentBlue.withAlpha(0.02f),
        bounds.getCentreX(), bounds.getBottom(),
        false
    );

    g.setGradientFill(fillGradient);
    g.fillPath(fillPath);
}

float SpectrumDisplay::frequencyToX(float frequency, float width) const
{
    // Logarithmic frequency to X position
    float logMin = std::log10(minFrequency);
    float logMax = std::log10(maxFrequency);
    float logFreq = std::log10(juce::jlimit(minFrequency, maxFrequency, frequency));

    return (logFreq - logMin) / (logMax - logMin) * width;
}

juce::Colour SpectrumDisplay::getColourForBand(int band, int totalBands, float level)
{
    // Interpolate from blue to pink across the frequency range
    float t = static_cast<float>(band) / static_cast<float>(totalBands - 1);

    juce::Colour baseColour = UIHelpers::Colors::accentBlue.interpolatedWith(
        UIHelpers::Colors::accentPink, t);

    // Brighten based on level
    return baseColour.brighter(level * 0.3f);
}

//==============================================================================
// AudioVisualizer Implementation
//==============================================================================

AudioVisualizer::AudioVisualizer()
{
    addAndMakeVisible(waveformDisplay);
    addAndMakeVisible(spectrumDisplay);

    // Start the timer for refreshing
    startTimerHz(refreshRate);
}

AudioVisualizer::~AudioVisualizer()
{
    stopTimer();
}

void AudioVisualizer::pushSamples(const float* leftChannel, const float* rightChannel, int numSamples)
{
    // Push to waveform display
    waveformDisplay.pushSamples(leftChannel, rightChannel, numSamples);

    // Create mono mix for spectrum
    // Note: We do this calculation here to avoid allocations in audio thread
    // by using the existing buffer logic in spectrum display
    // For simplicity, just use left channel (or could mix L+R)
    spectrumDisplay.pushSamples(leftChannel, numSamples);
}

void AudioVisualizer::setSampleRate(double sampleRate)
{
    spectrumDisplay.setSampleRate(sampleRate);
}

void AudioVisualizer::setWetness(float wetAmount)
{
    waveformDisplay.setWetness(wetAmount);
}

void AudioVisualizer::setLayout(Layout newLayout)
{
    layout = newLayout;

    // Update visibility based on layout
    waveformDisplay.setVisible(layout != Layout::SpectrumOnly);
    spectrumDisplay.setVisible(layout != Layout::WaveformOnly);

    resized();
}

void AudioVisualizer::setRefreshRate(int fps)
{
    refreshRate = juce::jlimit(15, 60, fps);
    if (visualizerEnabled)
    {
        stopTimer();
        startTimerHz(refreshRate);
    }
}

void AudioVisualizer::setEnabled(bool enabled)
{
    visualizerEnabled = enabled;

    if (enabled)
    {
        startTimerHz(refreshRate);
    }
    else
    {
        stopTimer();
    }
}

void AudioVisualizer::paint(juce::Graphics& g)
{
    // Draw container background if in overlay mode
    if (layout == Layout::Overlay)
    {
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);

        juce::ColourGradient bgGradient(
            UIHelpers::Colors::bgDark,
            bounds.getTopLeft(),
            UIHelpers::Colors::bgMid.darker(0.5f),
            bounds.getBottomRight(),
            false
        );
        g.setGradientFill(bgGradient);
        g.fillRoundedRectangle(bounds, 8.0f);

        g.setColour(UIHelpers::Colors::accentBlue.withAlpha(0.15f));
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
    }
}

void AudioVisualizer::resized()
{
    auto bounds = getLocalBounds();

    switch (layout)
    {
        case Layout::WaveformOnly:
            waveformDisplay.setBounds(bounds);
            break;

        case Layout::SpectrumOnly:
            spectrumDisplay.setBounds(bounds);
            break;

        case Layout::Stacked:
        {
            auto top = bounds.removeFromTop(bounds.getHeight() / 2);
            waveformDisplay.setBounds(top.reduced(0, 2));
            spectrumDisplay.setBounds(bounds.reduced(0, 2));
            break;
        }

        case Layout::SideBySide:
        {
            auto left = bounds.removeFromLeft(bounds.getWidth() / 2);
            waveformDisplay.setBounds(left.reduced(2, 0));
            spectrumDisplay.setBounds(bounds.reduced(2, 0));
            break;
        }

        case Layout::Overlay:
        {
            // Both fill the same area
            auto innerBounds = bounds.reduced(4);
            waveformDisplay.setBounds(innerBounds);
            spectrumDisplay.setBounds(innerBounds);
            spectrumDisplay.toFront(false);
            break;
        }
    }
}

void AudioVisualizer::timerCallback()
{
    // Update animation phase for any animated effects
    juce::uint32 currentTime = juce::Time::getMillisecondCounter();
    float deltaTime = (lastUpdateTime == 0)
        ? (1.0f / static_cast<float>(refreshRate))
        : static_cast<float>(currentTime - lastUpdateTime) / 1000.0f;

    deltaTime = juce::jmin(deltaTime, 0.1f);
    lastUpdateTime = currentTime;

    animationPhase += deltaTime;
    if (animationPhase > juce::MathConstants<float>::twoPi * 100.0f)
        animationPhase -= juce::MathConstants<float>::twoPi * 100.0f;

    // Repaint child components
    waveformDisplay.repaint();
    spectrumDisplay.repaint();
}

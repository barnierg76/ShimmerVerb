#include "PluginEditor.h"

ShimmerVerbEditor::ShimmerVerbEditor(ShimmerVerbProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    // Create and set up the custom LookAndFeel
    lookAndFeel = std::make_unique<OrganicLookAndFeel>();
    setLookAndFeel(lookAndFeel.get());

    //==========================================================================
    // Configure Audio Visualizer
    //==========================================================================
    visualizer.setLayout(AudioVisualizer::Layout::Stacked);
    visualizer.setSampleRate(processorRef.getSampleRate());
    visualizer.setRefreshRate(30);
    visualizer.getWaveformDisplay().setGlowRespondsToWetness(true);
    visualizer.getSpectrumDisplay().setStyle(SpectrumDisplay::Style::Blobs);
    addAndMakeVisible(visualizer);

    //==========================================================================
    // Configure Row 1 Knobs: Mix, Decay, Shimmer
    //==========================================================================

    // Mix Knob
    mixKnob.setLabel("Mix");
    mixKnob.setValueSuffix("%");
    mixKnob.setDecimalPlaces(1);
    mixKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(mixKnob);

    // Decay Knob
    decayKnob.setLabel("Decay");
    decayKnob.setValueSuffix("s");
    decayKnob.setDecimalPlaces(2);
    decayKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    decayKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(decayKnob);

    // Shimmer Knob
    shimmerKnob.setLabel("Shimmer");
    shimmerKnob.setValueSuffix("%");
    shimmerKnob.setDecimalPlaces(1);
    shimmerKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    shimmerKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(shimmerKnob);

    //==========================================================================
    // Configure Row 2 Knobs: Pitch, Damping, Pre-Delay
    //==========================================================================

    // Pitch Knob
    pitchKnob.setLabel("Pitch");
    pitchKnob.setValueSuffix("st");
    pitchKnob.setDecimalPlaces(1);
    pitchKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    pitchKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(pitchKnob);

    // Damping Knob
    dampingKnob.setLabel("Damping");
    dampingKnob.setValueSuffix("%");
    dampingKnob.setDecimalPlaces(1);
    dampingKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    dampingKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(dampingKnob);

    // Pre-Delay Knob
    preDelayKnob.setLabel("Pre-Delay");
    preDelayKnob.setValueSuffix("ms");
    preDelayKnob.setDecimalPlaces(1);
    preDelayKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    preDelayKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(preDelayKnob);

    //==========================================================================
    // Configure Row 3 Knobs: Mod Depth, Mod Rate, Width
    //==========================================================================

    // Mod Depth Knob
    modDepthKnob.setLabel("Mod Depth");
    modDepthKnob.setValueSuffix("%");
    modDepthKnob.setDecimalPlaces(1);
    modDepthKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    modDepthKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(modDepthKnob);

    // Mod Rate Knob
    modRateKnob.setLabel("Mod Rate");
    modRateKnob.setValueSuffix("Hz");
    modRateKnob.setDecimalPlaces(2);
    modRateKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    modRateKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(modRateKnob);

    // Width Knob
    widthKnob.setLabel("Width");
    widthKnob.setValueSuffix("%");
    widthKnob.setDecimalPlaces(1);
    widthKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    widthKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(widthKnob);

    //==========================================================================
    // Create APVTS Attachments (after knobs are visible)
    //==========================================================================
    auto& apvts = processorRef.getAPVTS();

    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "mix", mixKnob);
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "decay", decayKnob);
    shimmerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "shimmer", shimmerKnob);
    pitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "pitchShift", pitchKnob);
    dampingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "damping", dampingKnob);
    preDelayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "preDelay", preDelayKnob);
    modDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "modDepth", modDepthKnob);
    modRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "modRate", modRateKnob);
    widthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, "width", widthKnob);

    //==========================================================================
    // Window Setup
    //==========================================================================
    setSize(600, 400);
    setResizable(true, true);
    setResizeLimits(450, 300, 1200, 800);
    getConstrainer()->setFixedAspectRatio(1.5);

    // Start animation timer at 60fps
    lastAnimationTime = juce::Time::getMillisecondCounter();
    startTimerHz(static_cast<int>(targetFps));
}

ShimmerVerbEditor::~ShimmerVerbEditor()
{
    stopTimer();

    // Destroy attachments before knobs
    mixAttachment.reset();
    decayAttachment.reset();
    shimmerAttachment.reset();
    pitchAttachment.reset();
    dampingAttachment.reset();
    preDelayAttachment.reset();
    modDepthAttachment.reset();
    modRateAttachment.reset();
    widthAttachment.reset();

    // Reset LookAndFeel before destruction
    setLookAndFeel(nullptr);
}

void ShimmerVerbEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    //==========================================================================
    // Light Brushed Metal Background (UA Style)
    //==========================================================================
    UIHelpers::drawBrushedMetal(g, bounds, true, 0.12f);

    // Outer frame/border (dark edge like hardware)
    g.setColour(juce::Colour(0xff404048));
    g.drawRect(bounds, 3.0f);

    // Inner bevel highlight (top-left)
    g.setColour(UIHelpers::Colors::metalHighlight.withAlpha(0.5f));
    g.drawLine(3, 3, bounds.getWidth() - 3, 3, 1.0f);
    g.drawLine(3, 3, 3, bounds.getHeight() - 3, 1.0f);

    // Inner bevel shadow (bottom-right)
    g.setColour(UIHelpers::Colors::shadowDark.withAlpha(0.4f));
    g.drawLine(3, bounds.getHeight() - 3, bounds.getWidth() - 3, bounds.getHeight() - 3, 1.0f);
    g.drawLine(bounds.getWidth() - 3, 3, bounds.getWidth() - 3, bounds.getHeight() - 3, 1.0f);

    //==========================================================================
    // Decorative Screws (phillips head style)
    //==========================================================================
    const float screwSize = 12.0f;
    const float screwMargin = 14.0f;

    UIHelpers::drawScrew(g, {screwMargin, screwMargin}, screwSize);
    UIHelpers::drawScrew(g, {bounds.getWidth() - screwMargin, screwMargin}, screwSize);
    UIHelpers::drawScrew(g, {screwMargin, bounds.getHeight() - screwMargin}, screwSize);
    UIHelpers::drawScrew(g, {bounds.getWidth() - screwMargin, bounds.getHeight() - screwMargin}, screwSize);

    //==========================================================================
    // Title Section (silk-screened look)
    //==========================================================================
    // Title - dark text on light metal (like printed on hardware)
    g.setColour(UIHelpers::Colors::textBright);
    g.setFont(juce::Font(28.0f).boldened());
    g.drawText("SHIMMERVERB", juce::Rectangle<float>(30, 12, bounds.getWidth() - 60, 35),
               juce::Justification::centred);

    // Subtitle
    g.setColour(UIHelpers::Colors::textNormal);
    g.setFont(juce::Font(11.0f));
    g.drawText("ETHEREAL SHIMMER REVERB", juce::Rectangle<float>(30, 42, bounds.getWidth() - 60, 16),
               juce::Justification::centred);

    // Red accent square (like UA branding)
    g.setColour(UIHelpers::Colors::accentRed);
    g.fillRect(bounds.getWidth() / 2.0f - 6.0f, 38.0f, 12.0f, 3.0f);

    //==========================================================================
    // VU Meter (vintage style, top right)
    //==========================================================================
    auto vuBounds = juce::Rectangle<float>(bounds.getWidth() - 130, 8, 115, 52);

    // Get current output level for VU meter
    float vuLevel = 0.5f;  // Default middle position
    auto mixValue = processorRef.getAPVTS().getRawParameterValue("mix");
    if (mixValue != nullptr)
        vuLevel = *mixValue / 100.0f;

    UIHelpers::drawVUMeter(g, vuBounds, vuLevel);

    //==========================================================================
    // Main Control Panel (recessed area for knobs)
    //==========================================================================
    auto controlPanelBounds = juce::Rectangle<float>(
        bounds.getWidth() * 0.35f + 10,
        68.0f,
        bounds.getWidth() * 0.63f - 25,
        bounds.getHeight() - 85.0f
    );

    // Dark recessed panel for controls
    g.setColour(juce::Colour(0xff303038));
    g.fillRoundedRectangle(controlPanelBounds, 6.0f);

    // Inner shadow
    g.setColour(UIHelpers::Colors::shadowDark.withAlpha(0.6f));
    g.drawRoundedRectangle(controlPanelBounds.reduced(1), 5.0f, 2.0f);

    // Subtle inner highlight at bottom
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.drawLine(controlPanelBounds.getX() + 10, controlPanelBounds.getBottom() - 2,
               controlPanelBounds.getRight() - 10, controlPanelBounds.getBottom() - 2, 1.0f);

    //==========================================================================
    // Visualizer Panel (left inset - darker)
    //==========================================================================
    auto vizPanelBounds = juce::Rectangle<float>(
        15.0f,
        68.0f,
        bounds.getWidth() * 0.35f - 10,
        bounds.getHeight() - 85.0f
    );

    // Dark recessed panel
    g.setColour(juce::Colour(0xff1a1a22));
    g.fillRoundedRectangle(vizPanelBounds, 6.0f);

    // Frame
    g.setColour(juce::Colour(0xff404048));
    g.drawRoundedRectangle(vizPanelBounds, 6.0f, 2.0f);

    // Label
    g.setColour(UIHelpers::Colors::textWhite.withAlpha(0.7f));
    g.setFont(juce::Font(9.0f).boldened());
    g.drawText("ANALYZER", vizPanelBounds.getX() + 8, vizPanelBounds.getY() + 4, 60, 12,
               juce::Justification::centredLeft);

    //==========================================================================
    // Power LED (green when active)
    //==========================================================================
    auto ledBounds = juce::Rectangle<float>(bounds.getWidth() - 145, 36, 10, 10);
    UIHelpers::drawLED(g, ledBounds, true, UIHelpers::Colors::meterGreen);

    // "POWER" label
    g.setColour(UIHelpers::Colors::textNormal);
    g.setFont(juce::Font(7.0f));
    g.drawText("PWR", ledBounds.translated(-2, 11), juce::Justification::centred);
}

void ShimmerVerbEditor::resized()
{
    auto bounds = getLocalBounds();
    const int w = bounds.getWidth();
    const int h = bounds.getHeight();

    //==========================================================================
    // Visualizer Panel (left side, matching paint() coordinates)
    //==========================================================================
    auto vizBounds = juce::Rectangle<int>(
        20,
        82,
        static_cast<int>(w * 0.35f) - 20,
        h - 100
    );
    visualizer.setBounds(vizBounds);

    //==========================================================================
    // Knobs Panel (right side, matching paint() coordinates)
    //==========================================================================
    auto controlBounds = juce::Rectangle<int>(
        static_cast<int>(w * 0.35f) + 20,
        75,
        static_cast<int>(w * 0.63f) - 45,
        h - 95
    );

    // Calculate knob grid layout (3 columns x 3 rows)
    const int numCols = 3;
    const int numRows = 3;
    const int knobSpacing = 10;

    int knobWidth = (controlBounds.getWidth() - (numCols - 1) * knobSpacing) / numCols;
    int knobHeight = (controlBounds.getHeight() - (numRows - 1) * knobSpacing) / numRows;

    // Keep knobs square-ish
    int knobSize = juce::jmin(knobWidth, knobHeight);
    knobSize = juce::jmin(knobSize, 95);  // Max size cap

    // Center the grid
    int totalGridWidth = knobSize * numCols + knobSpacing * (numCols - 1);
    int totalGridHeight = knobSize * numRows + knobSpacing * (numRows - 1);

    int gridOffsetX = controlBounds.getX() + (controlBounds.getWidth() - totalGridWidth) / 2;
    int gridOffsetY = controlBounds.getY() + (controlBounds.getHeight() - totalGridHeight) / 2;

    // Helper lambda to get knob bounds
    auto getKnobBounds = [&](int col, int row) -> juce::Rectangle<int>
    {
        int x = gridOffsetX + col * (knobSize + knobSpacing);
        int y = gridOffsetY + row * (knobSize + knobSpacing);
        return juce::Rectangle<int>(x, y, knobSize, knobSize);
    };

    // Row 1: Mix, Decay, Shimmer (main controls)
    mixKnob.setBounds(getKnobBounds(0, 0));
    decayKnob.setBounds(getKnobBounds(1, 0));
    shimmerKnob.setBounds(getKnobBounds(2, 0));

    // Row 2: Pitch, Damping, Pre-Delay
    pitchKnob.setBounds(getKnobBounds(0, 1));
    dampingKnob.setBounds(getKnobBounds(1, 1));
    preDelayKnob.setBounds(getKnobBounds(2, 1));

    // Row 3: Mod Depth, Mod Rate, Width
    modDepthKnob.setBounds(getKnobBounds(0, 2));
    modRateKnob.setBounds(getKnobBounds(1, 2));
    widthKnob.setBounds(getKnobBounds(2, 2));
}

void ShimmerVerbEditor::timerCallback()
{
    // Calculate delta time for smooth animation
    auto currentTime = juce::Time::getMillisecondCounter();
    float deltaTime = static_cast<float>(currentTime - lastAnimationTime) / 1000.0f;
    lastAnimationTime = currentTime;

    // Clamp delta time to avoid jumps
    deltaTime = juce::jlimit(0.0f, 0.1f, deltaTime);

    // Update LookAndFeel animation phase for breathing effects
    if (lookAndFeel != nullptr)
    {
        lookAndFeel->updateAnimationPhase(deltaTime);
    }

    // Update visualizer wetness from mix parameter
    auto mixValue = processorRef.getAPVTS().getRawParameterValue("mix");
    if (mixValue != nullptr)
    {
        visualizer.setWetness(*mixValue / 100.0f);
    }
}

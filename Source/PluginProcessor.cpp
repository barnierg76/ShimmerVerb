#include "PluginProcessor.h"
#include "PluginEditor.h"

ShimmerVerbProcessor::ShimmerVerbProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

ShimmerVerbProcessor::~ShimmerVerbProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ShimmerVerbProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Mix (dry/wet)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mix", 1},
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Decay time
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"decay", 1},
        "Decay",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),
        2.0f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    // Shimmer amount
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"shimmer", 1},
        "Shimmer",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        30.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Pitch shift (semitones)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"pitchShift", 1},
        "Pitch",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f),
        12.0f,
        juce::AudioParameterFloatAttributes().withLabel("st")));

    // Damping
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"damping", 1},
        "Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Pre-delay
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"preDelay", 1},
        "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f),
        20.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    // Modulation depth
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"modDepth", 1},
        "Mod Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        20.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Modulation rate
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"modRate", 1},
        "Mod Rate",
        juce::NormalisableRange<float>(0.1f, 5.0f, 0.01f, 0.5f),
        0.5f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    // Stereo width
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"width", 1},
        "Width",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    return {params.begin(), params.end()};
}

const juce::String ShimmerVerbProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ShimmerVerbProcessor::acceptsMidi() const { return false; }
bool ShimmerVerbProcessor::producesMidi() const { return false; }
bool ShimmerVerbProcessor::isMidiEffect() const { return false; }
double ShimmerVerbProcessor::getTailLengthSeconds() const { return 10.0; }

int ShimmerVerbProcessor::getNumPrograms() { return 1; }
int ShimmerVerbProcessor::getCurrentProgram() { return 0; }
void ShimmerVerbProcessor::setCurrentProgram(int) {}
const juce::String ShimmerVerbProcessor::getProgramName(int) { return {}; }
void ShimmerVerbProcessor::changeProgramName(int, const juce::String&) {}

void ShimmerVerbProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Initialize smoothed values with 50ms ramp time
    const double smoothTime = 0.05;
    mixSmoothed.reset(sampleRate, smoothTime);
    decaySmoothed.reset(sampleRate, smoothTime);
    shimmerSmoothed.reset(sampleRate, smoothTime);
    pitchShiftSmoothed.reset(sampleRate, smoothTime);
    dampingSmoothed.reset(sampleRate, smoothTime);
    preDelaySmoothed.reset(sampleRate, smoothTime);
    modDepthSmoothed.reset(sampleRate, smoothTime);
    modRateSmoothed.reset(sampleRate, smoothTime);
    widthSmoothed.reset(sampleRate, smoothTime);

    // Set initial values
    mixSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("mix"));
    decaySmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("decay"));
    shimmerSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("shimmer"));
    pitchShiftSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("pitchShift"));
    dampingSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("damping"));
    preDelaySmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("preDelay"));
    modDepthSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("modDepth"));
    modRateSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("modRate"));
    widthSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("width"));

    // Prepare the shimmer engine
    shimmerEngine.prepare(sampleRate, samplesPerBlock);
}

void ShimmerVerbProcessor::releaseResources()
{
    shimmerEngine.reset();
}

bool ShimmerVerbProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
        layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void ShimmerVerbProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Update smoothed parameter targets
    mixSmoothed.setTargetValue(*apvts.getRawParameterValue("mix"));
    decaySmoothed.setTargetValue(*apvts.getRawParameterValue("decay"));
    shimmerSmoothed.setTargetValue(*apvts.getRawParameterValue("shimmer"));
    pitchShiftSmoothed.setTargetValue(*apvts.getRawParameterValue("pitchShift"));
    dampingSmoothed.setTargetValue(*apvts.getRawParameterValue("damping"));
    preDelaySmoothed.setTargetValue(*apvts.getRawParameterValue("preDelay"));
    modDepthSmoothed.setTargetValue(*apvts.getRawParameterValue("modDepth"));
    modRateSmoothed.setTargetValue(*apvts.getRawParameterValue("modRate"));
    widthSmoothed.setTargetValue(*apvts.getRawParameterValue("width"));

    // Get smoothed parameter values for this block
    // We use getNextValue() to advance the smoothing and get current values
    const float mix = mixSmoothed.getNextValue();
    const float decay = decaySmoothed.getNextValue();
    const float shimmer = shimmerSmoothed.getNextValue();
    const float pitchShift = pitchShiftSmoothed.getNextValue();
    const float damping = dampingSmoothed.getNextValue();
    const float preDelay = preDelaySmoothed.getNextValue();
    const float modDepth = modDepthSmoothed.getNextValue();
    const float modRate = modRateSmoothed.getNextValue();
    const float width = widthSmoothed.getNextValue();

    // Process through the shimmer engine
    shimmerEngine.process(buffer,
                          mix,
                          decay,
                          shimmer,
                          pitchShift,
                          damping,
                          preDelay,
                          modDepth,
                          modRate,
                          width);

    // Push processed audio to visualizer (if editor is open)
    if (auto* editor = getActiveEditor())
    {
        const float* leftChannel = buffer.getReadPointer(0);
        const float* rightChannel = buffer.getNumChannels() > 1 ? buffer.getReadPointer(1) : leftChannel;

        editor->getVisualizer().pushSamples(leftChannel, rightChannel, buffer.getNumSamples());
        editor->getVisualizer().setWetness(mix / 100.0f);
    }
}

bool ShimmerVerbProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* ShimmerVerbProcessor::createEditor()
{
    return new ShimmerVerbEditor(*this);
}

ShimmerVerbEditor* ShimmerVerbProcessor::getActiveEditor() const
{
    return dynamic_cast<ShimmerVerbEditor*>(AudioProcessor::getActiveEditor());
}

void ShimmerVerbProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ShimmerVerbProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ShimmerVerbProcessor();
}

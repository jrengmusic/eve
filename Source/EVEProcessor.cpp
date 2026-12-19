#include "EVEView.h"
#include "EVEProcessor.h"

EVEProcessor::EVEProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
#endif
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif// not JucePlugin_IsMidiEffect
      )
#endif// !JucePlugin_PreferredChannelConfigurations
{
    const auto settings { layout.getOrCreateSettings() };

    layout.populateTree (model, settings);

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::styleRegisterStyle };
#endif
        styleManager.create (layout.fonts, settings);
    }

    auto terminal { model.getProperties().getChildWithName (jam::Identifier::toType (Id::terminal)) };

    EXPECT (terminal.isValid());

    applyRule (
        Id::size,
        [] (jam::Properties& tree)
        {
            const auto [width, height] { jam::ViewManager::getUISize<jam::MarkdownDocument> (
                files::viewLayout) };

            tree.setProperty (Id::width, width, nullptr);
            tree.setProperty (Id::height, height, nullptr);
        },
        terminal);

    model.getProperties().setProperty (Id::uuid, jam::UUID {}.value, nullptr);

    applyRule (
        Id::server,
        [] (jam::PropertiesConnection&)
        {
        },
        connection);

    model.getProperties().addListener (&connection);
    model.getProperties().addListener (this);
#if JAM_USING_PROFILER
    processorLayout.reset();
#endif
}

EVEProcessor::~EVEProcessor()
{
#if JAM_USING_PROFILER
    processorDelete.emplace (Id::processorDelete);
#endif
    model.getProperties().removeListener (this);
    model.getProperties().removeListener (&connection);
}

const juce::String EVEProcessor::getName() const
{
    return JucePlugin_Name;
}

bool EVEProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool EVEProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool EVEProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double EVEProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int EVEProcessor::getNumPrograms()
{
    return 1;
}

int EVEProcessor::getCurrentProgram()
{
    return 0;
}

void EVEProcessor::setCurrentProgram (int index)
{
    jam::ignoreUnused (index);
}

const juce::String EVEProcessor::getProgramName (int index)
{
    jam::ignoreUnused (index);
    return {};
}

void EVEProcessor::changeProgramName (int index, const juce::String& newName)
{
    jam::ignoreUnused (index, newName);
}

void EVEProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    jam::ignoreUnused (sampleRate, samplesPerBlock);
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::processorPrepare };
#endif
    terminalProcessor.prepare();
}

void EVEProcessor::releaseResources()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::processorRelease };
#endif
    terminalProcessor.releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool EVEProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    jam::ignoreUnused (layouts);
#if JucePlugin_IsMidiEffect
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        and layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

bool EVEProcessor::supportsDoublePrecisionProcessing() const
{
    return true;
}

template<typename SampleType>
void EVEProcessor::process (juce::AudioBuffer<SampleType>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const auto numInputChannels { getTotalNumInputChannels() };
    const auto numOutputChannels { getTotalNumOutputChannels() };

    for (auto channelIndex { numInputChannels }; channelIndex < numOutputChannels; ++channelIndex)
        buffer.clear (channelIndex, 0, buffer.getNumSamples());
}

void EVEProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    jam::ignoreUnused (midiMessages);
    process (buffer);
}

void EVEProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages)
{
    jam::ignoreUnused (midiMessages);
    process (buffer);
}

bool EVEProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* EVEProcessor::createEditor()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::processorEditor };
#endif
    return new EVEView (model, layout, *this);
}

void EVEProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    {
        const jam::MessageManagerLock messageManagerLock;
        jam::ignoreUnused (terminalProcessor.getModel().copyState());
    }

    const auto& document { *jam::MarkdownDocument::getOrCreate (
        files::parametersLayout) };
    auto state { model.copyState() };
    auto terminal { state.getChildWithName (jam::Identifier::toType (Id::terminal)) };

    EXPECT (terminal.isValid());

    for (auto* row : document.getTableRows (Id::model))
        if (document.hasTableValue (*row, Id::runtime))
            terminal.removeProperty (row->id, nullptr);

    terminal.removeChild (
        terminal.getChildWithName (jam::Identifier::toType (Id::gridStarts)), nullptr);
    jam::MemoryBlock block;
    jam::MemoryOutputStream stream { block, false };
    state.writeToStream (stream);
    destData.replaceAll (block.getData(), block.getSize());
}

void EVEProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto state { jam::Properties::readFromData (data, sizeInBytes) }; state.isValid() and state.hasProperty (Id::uuid))
    {
        jam::Properties::applyFunctionRecursively (state, [] (jam::Properties& tree) -> bool
        {
            if (tree.hasProperty (Id::uuid))
                tree.setProperty (Id::uuid, jam::UUID {}.value, nullptr);

            return false;
        });

        suspendProcessing (true);
        terminalProcessor.setState (state);
        model.setState (state);
        suspendProcessing (false);
    }
}

void EVEProcessor::propertyChanged (jam::Properties&, const jam::Identifier& property)
{
    const jam::Identifier propertyId { property };
#if JAM_USING_PROFILER
    if (propertyId == Id::numPrompts)
        launchPrompt.reset();
#endif

    if (propertyId == Id::winsize)
        terminalProcessor.prepare();

    static const std::array hostRows { Id::title, Id::foregroundProcess, Id::cwd,
                                       Id::zoom,  Id::shellExited,       Id::markdownFile };

    if (std::find (hostRows.begin(), hostRows.end(), propertyId) != hostRows.end())
        updateHostDisplay (
            ChangeDetails {}.withParameterInfoChanged (true).withNonParameterStateChanged (true));
}

EVETerminalProcessor& EVEProcessor::getTerminalProcessor() noexcept
{
    return terminalProcessor;
}

juce::AudioProcessorParameter* EVEProcessor::getBypassParameter() const
{
    return model.getParameter (jam::String::toTag (Id::bypass));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EVEProcessor();
}

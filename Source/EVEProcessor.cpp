#include "EVEView.h"
#include "EVEProcessor.h"

EVEProcessor::EVEProcessor()
    : AudioProcessor (jam::PluginHostType::getPluginLoadedAs() == jam::AudioProcessor::WrapperType::standalone
                          ? BusesProperties()
                          : BusesProperties()
                                .withInput ("Input", jam::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", jam::AudioChannelSet::stereo(), true))
{
    const auto settings { layout.getOrCreateSettings() };

    layout.populateTree (model, settings);

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::styleRegisterStyle };
#endif
        styleManager.create (jam::ResourceFetchers { BinaryData::fetcher }, settings);
    }

    auto terminal { model.getProperties().getChildWithName (jam::Identifier::toType (Id::terminal)) };

    applyRule (
        Id::size,
        [] (jam::Properties& tree)
        {
            const auto uiSize { jam::ViewManager::getUISize<jam::MarkdownDocument> (files::viewLayout) };

            tree.setProperty (Id::width, uiSize.getWidth(), nullptr);
            tree.setProperty (Id::height, uiSize.getHeight(), nullptr);
        },
        terminal);

    model.getProperties().setProperty (Id::uuid, jam::UUID {}.value, nullptr);

    applyRule (
        Id::server,
        [] (jam::PropertiesConnection&)
        {
        },
        connection);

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
}

jam::String EVEProcessor::getName() const
{
    return jam::String { ProjectInfo::projectName };
}

bool EVEProcessor::acceptsMidi() const noexcept
{
    return false;
}

bool EVEProcessor::producesMidi() const noexcept
{
    return false;
}

double EVEProcessor::getTailLengthSeconds() const noexcept
{
    return 0.0;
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

bool EVEProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output { layouts.getMainOutputChannelSet() };

    return (output == jam::AudioChannelSet::mono() or output == jam::AudioChannelSet::stereo())
           and output == layouts.getMainInputChannelSet();
}

bool EVEProcessor::supportsDoublePrecisionProcessing() const noexcept
{
    return true;
}

template<typename SampleType>
void EVEProcessor::process (jam::AudioBuffer<SampleType>& buffer)
{
    jam::ScopedNoDenormals noDenormals;
    const auto numInputChannels { getTotalNumInputChannels() };
    const auto numOutputChannels { getTotalNumOutputChannels() };

    for (auto channelIndex { numInputChannels }; channelIndex < numOutputChannels; ++channelIndex)
        buffer.clear (channelIndex, 0, buffer.getNumSamples());
}

void EVEProcessor::processBlock (jam::AudioBuffer<float>& buffer, jam::MidiBuffer& midiMessages)
{
    jam::ignoreUnused (midiMessages);
    process (buffer);
}

void EVEProcessor::processBlock (jam::AudioBuffer<double>& buffer, jam::MidiBuffer& midiMessages)
{
    jam::ignoreUnused (midiMessages);
    process (buffer);
}

bool EVEProcessor::hasEditor() const noexcept
{
    return true;
}

std::unique_ptr<jam::AudioProcessorEditor> EVEProcessor::createEditor()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::processorEditor };
#endif
    return std::make_unique<EVEView> (model, layout, *this);
}

jam::MemoryBlock EVEProcessor::getStateInformation() const
{
    const auto& document { *jam::MarkdownDocument::getOrCreate (
        files::parametersLayout) };
    auto state (model.copyState());
    const auto terminalSnapshot (terminalProcessor.getModel().copyState());
    auto terminal { state.getChildWithName (jam::Identifier::toType (Id::terminal)) };

    terminal.copyPropertiesAndChildrenFrom (terminalSnapshot, nullptr);

    for (auto* row : document.getTableRows (Id::model))
        if (document.hasTableValue (*row, Id::runtime))
            terminal.removeProperty (row->id, nullptr);

    terminal.removeChild (
        terminal.getChildWithName (jam::Identifier::toType (Id::gridStarts)), nullptr);
    jam::MemoryBlock block;
    jam::MemoryOutputStream stream { block, false };
    state.writeToStream (stream);
    return block;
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
        layout.setMessage (model, layout.getOrCreateSettings());
        terminalProcessor.prepare();
        suspendProcessing (false);
    }
}

void EVEProcessor::propertyChanged (jam::Properties&, const jam::Identifier& property)
{
#if JAM_USING_PROFILER
    if (property == Id::numPrompts)
        launchPrompt.reset();
#endif

    if (property == Id::winsize)
        terminalProcessor.prepare();

    static const std::array hostRows { Id::title, Id::foregroundProcess, Id::cwd,
                                       Id::zoom,  Id::shellExited,       Id::markdownFile };

    if (std::find (hostRows.begin(), hostRows.end(), property) != hostRows.end())
        updateHostDisplay (ChangeDetails { false, true, false, true });
}

void EVEProcessor::propertiesRedirected (jam::Properties& tree)
{
    tree.addListener (this);
}

EVETerminalProcessor& EVEProcessor::getTerminalProcessor() noexcept
{
    return terminalProcessor;
}

jam::AudioProcessorParameter* EVEProcessor::getBypassParameter() const noexcept
{
    return model.getParameter (jam::String::toTag (Id::bypass));
}

std::unique_ptr<jam::AudioProcessor> createPluginFilter()
{
    return std::make_unique<EVEProcessor>();
}

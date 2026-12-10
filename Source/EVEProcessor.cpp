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

    auto terminal { model.state.getChildWithName (jam::Identifier::toType (Id::terminal).toJuceIdentifier()) };

    assert (terminal.isValid());

    applyRule (
        Id::size,
        [] (juce::ValueTree& tree)
        {
            const auto [width, height] { jam::ViewManager::getUISize<jam::MarkdownDocument> (
                files::viewLayout) };

            tree.setProperty (Id::width.toJuceIdentifier(), width, nullptr);
            tree.setProperty (Id::height.toJuceIdentifier(), height, nullptr);
        },
        terminal);

    model.state.setProperty (Id::uuid.toJuceIdentifier(), jam::UUID {}.value, nullptr);

    applyRule (
        Id::server,
        [] (jam::ModelConnection&)
        {
        },
        connection);

    model.state.addListener (&connection);
    model.state.addListener (this);
#if JAM_USING_PROFILER
    processorLayout.reset();
#endif
}

EVEProcessor::~EVEProcessor()
{
#if JAM_USING_PROFILER
    processorDelete.emplace (Id::processorDelete);
#endif
    model.state.removeListener (this);
    model.state.removeListener (&connection);
}

const juce::String EVEProcessor::getName() const { return JucePlugin_Name; }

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

double EVEProcessor::getTailLengthSeconds() const { return 0.0; }

int EVEProcessor::getNumPrograms() { return 1; }

int EVEProcessor::getCurrentProgram() { return 0; }

void EVEProcessor::setCurrentProgram ([[maybe_unused]] int index) {}

const juce::String EVEProcessor::getProgramName ([[maybe_unused]] int index)
{
    return {};
}

void EVEProcessor::changeProgramName ([[maybe_unused]] int index, [[maybe_unused]] const juce::String& newName)
{
}

void EVEProcessor::prepareToPlay ([[maybe_unused]] double sampleRate, [[maybe_unused]] int samplesPerBlock)
{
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
bool EVEProcessor::isBusesLayoutSupported ([[maybe_unused]] const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        and layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if not JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

bool EVEProcessor::supportsDoublePrecisionProcessing() const { return true; }

template<typename SampleType>
void EVEProcessor::process (juce::AudioBuffer<SampleType>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    auto nInput { getTotalNumInputChannels() };
    auto nOutput { getTotalNumOutputChannels() };

    for (auto i { nInput }; i < nOutput; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());
}

void EVEProcessor::processBlock (juce::AudioBuffer<float>& buffer, [[maybe_unused]] juce::MidiBuffer& midiMessages)
{
    process (buffer);
}

void EVEProcessor::processBlock (juce::AudioBuffer<double>& buffer, [[maybe_unused]] juce::MidiBuffer& midiMessages)
{
    process (buffer);
}

bool EVEProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* EVEProcessor::createEditor()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::processorEditor };
#endif
    return new EVEView (model, layout, *this);
}

void EVEProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    terminalProcessor.flush();

    const auto& document { *jam::MarkdownDocument::getOrCreate (
        files::parametersLayout) };
    auto state { model.copyState() };
    auto terminal { state.getChildWithName (jam::Identifier::toType (Id::terminal).toJuceIdentifier()) };

    assert (terminal.isValid());

    for (auto* row : document.getTableRows (Id::model))
        if (document.hasTableValue (*row, Id::runtime))
            terminal.removeProperty (row->id.toJuceIdentifier(), nullptr);

    terminal.removeChild (
        terminal.getChildWithName (jam::Identifier::toType (Id::gridStarts).toJuceIdentifier()), nullptr);

    juce::MemoryOutputStream stream { destData, false };
    state.writeToStream (stream);
}

void EVEProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto state { juce::ValueTree::readFromData (data, sizeInBytes) }; state.isValid() and state.hasProperty (Id::uuid.toJuceIdentifier()))
    {
        jam::Model::applyFunctionRecursively (state, [] (const juce::ValueTree& tree) -> bool
        {
            if (tree.hasProperty (Id::uuid.toJuceIdentifier()))
            {
                auto row { tree };
                row.setProperty (Id::uuid.toJuceIdentifier(), jam::UUID {}.value, nullptr);
            }

            return false;
        });

        suspendProcessing (true);
        terminalProcessor.setState (state);
        model.setState (state);
        suspendProcessing (false);
    }
}

void EVEProcessor::valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier& property)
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

EVETerminalProcessor& EVEProcessor::getTerminalProcessor() noexcept { return terminalProcessor; }

juce::AudioProcessorParameter* EVEProcessor::getBypassParameter() const
{
    return model.getParameter (jam::String::toTag (Id::bypass).toJuceString());
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EVEProcessor(); }

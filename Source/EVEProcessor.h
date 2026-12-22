#pragma once
#include "EVETerminalProcessor.h"

/**
 * @brief Plugin entry of EVE. It owns the state, the terminal chain and the settings, and it gives the host an effect that passes audio through.
 *
 * The terminal chain runs on its own clock, so the audio thread never waits for the terminal.
 */
class EVEProcessor
    : public jam::AudioProcessor
    , public jam::ENAXClientExtensions
    , private jam::Properties::Listener
{
public:
    /** @brief Fills the state tree from the layout and the settings, gives the instance its UUID, and joins the listeners of the state tree. */
    EVEProcessor();
    /**
     * @brief Removes the processor and the connection from the listeners of the model state.
     *
     * In a profile build, the call first opens the `processorDelete` zone. The zone ends when its member is destroyed,
     * after this body. The members release in reverse order of declaration.
     */
    ~EVEProcessor() override;

    /**
     * @brief Tells the terminal processor to prepare. It stops its clock, then opens the TTY when none exists and the window size is valid.
     *
     * The clock starts only when the window size is valid and a TTY exists after that open attempt. Without a valid window size, the clock stays stopped.
     * A failed TTY open leaves no TTY, so the clock stays stopped.
     * The terminal chain does not use the sample rate and the block size.
     *
     * @param sampleRate       Sample rate of the host. The call does not use it.
     * @param samplesPerBlock  Block size of the host. The call does not use it.
     */
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;

    /**
     * @brief Tells the terminal processor to release its resources. It stops the clock, cancels the pending update, then closes the clock.
     *
     * The TTY stays open. releaseResources() does not close it.
     */
    void releaseResources() override;

    /**
     * @brief Accepts mono or stereo, with the same layout on the input and the output.
     * @param layouts Layout that the host asks for.
     * @return `true` when the layout is accepted.
     */
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    /** @brief Returns `true`, because process() takes both sample types. */
    bool supportsDoublePrecisionProcessing() const noexcept override;

    /** @brief Runs process() on a `float` block. The MIDI messages are not used. */
    void processBlock (jam::AudioBuffer<float>&, jam::MidiBuffer&) override;
    /** @brief Runs process() on a `double` block. The MIDI messages are not used. */
    void processBlock (jam::AudioBuffer<double>&, jam::MidiBuffer&) override;

    /** @brief Returns `true`, because the terminal needs a view. */
    bool hasEditor() const noexcept override;

    /** @brief Returns the project name. */
    jam::String getName() const override;

    /** @brief Returns `false`. The keys come from the view, not from MIDI. */
    bool acceptsMidi() const noexcept override;
    /** @brief Returns `false`. */
    bool producesMidi() const noexcept override;
    /** @brief Returns 0, because the audio path has no delay. */
    double getTailLengthSeconds() const noexcept override;

    /**
     * @brief Returns the model state as bytes, so a host can restore it.
     *
     * The `terminal` child takes the values of a copy of the terminal Model, which holds the values that the Model has not flushed yet.
     * The call removes the model rows that `parameters.md` marks runtime, and the `gridStarts` child, from the state that it writes.
     *
     * @return The state bytes.
     */
    jam::MemoryBlock getStateInformation() const override;

    /**
     * @brief Restores the model state from host data.
     *
     * Bytes that do not form a valid tree leave the state unchanged.
     * A valid tree suspends the audio processing. The terminal chain then takes the values of the `terminal` child through
     * `EVETerminalProcessor::setState()`, and the model takes the tree. The message row then takes the current message of
     * the config files, because the message in the tree can be old. The audio processing then resumes.
     *
     * @param data         Bytes that `getStateInformation` wrote.
     * @param sizeInBytes  Number of bytes.
     */
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** @brief Returns the terminal processor of the plugin. */
    EVETerminalProcessor& getTerminalProcessor() noexcept;

    /** @brief Returns the bypass parameter of the model, for the host. */
    jam::AudioProcessorParameter* getBypassParameter() const noexcept override;

private:
    /**
     * @brief Passes the input through, and clears each output channel that has no input. It runs on the audio thread.
     * @tparam SampleType `float` or `double`.
     * @param buffer Audio of the block.
     */
    template<typename SampleType>
    void process (jam::AudioBuffer<SampleType>& buffer);

    /** @brief Returns a new `EVEView` on the model and the layout. The caller owns it. */
    std::unique_ptr<jam::AudioProcessorEditor> createEditor() override;

    /**
     * @brief Passes a changed model row to the host display or to the terminal chain.
     *
     * The row `winsize` calls `terminalProcessor.prepare()`.
     * The rows `title`, `foregroundProcess`, `cwd`, `zoom`, `shellExited` and `markdownFile` call `updateHostDisplay()` with the
     * parameter info and the non-parameter state flagged as changed.
     * With `JAM_USING_PROFILER` set, the `numPrompts` row resets `launchPrompt`.
     * Any other row has no effect.
     *
     * @param tree      Tree that changed. Not used.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
    /**
     * @brief Joins the listeners of the new state tree after a state restore, because a listener belongs to the tree that it joined.
     * @param tree State tree after the redirect.
     */
    void propertiesRedirected (jam::Properties& tree) override;

    Generated generated;

#if JAM_USING_PROFILER
    jam::SharedInstance<jam::Profiler> profiler { std::in_place, jam::Profiler::defaultCapacity };
    std::optional<jam::Profiler::Zone> processorDelete;
    std::optional<jam::Profiler::Zone> launchPrompt { std::in_place, Id::launchPrompt };
    std::optional<jam::Profiler::Zone> processorLayout { std::in_place, Id::processorLayout };
#endif

#if JAM_DEBUG
    jam::Logger logger { jam::File::getDebugLog() };///< Debug log of a debug build. `LOG` writes to its file.
#endif

    jam::PluginEditorLayout layout {
        jam::PluginEditorLayout::create<jam::SettingsDocument<jam::ConfigDocument>> (
            BinaryData::fetcher,
            files::viewLayout,
            files::viewLayout.toString(),
            [this] (const auto& fallback)
            {
                applyRule (Id::engine, fallback);
            })
    };

    jam::ParameterManager parameterManager {
        jam::String { ProjectInfo::projectName },
        files::markdownSettingsDirectory,
        files::markdownSettingsFileName,
        &jam::SettingsDocument<jam::ConfigDocument>::getSettingsValue,
        &jam::SettingsDocument<jam::ConfigDocument>::setSettingsValue
    };

    jam::AudioModel model { parameterManager,
                            *this,
                            jam::ParameterLayout::get (*jam::MarkdownDocument::getOrCreate (
                                files::parametersLayout)) };

    jam::SharedInstance<jam::StyleManager> styleManager;

    /** @brief Terminal chain. It is declared after model, so it is destroyed before the model that it writes to. */
    EVETerminalProcessor terminalProcessor { *this, model };

    /**
     * @brief Client connection to the server of END. It carries the model state of this plugin.
     *
     * The connection is declared after model, so it is destroyed before model. The constructor adds it as a listener of
     * the state tree. setStateInformation() restores through jam::AudioModel::setState(), which redirects the state tree to a new
     * root. The redirect tells each listener, and the connection adopts the new root.
     * The constructor runs the server rule of the ENAX extensions, which connects the connection. That rule is registered
     * only under END.
     */
    jam::PropertiesConnection connection { model.getProperties() };

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (EVEProcessor)
};

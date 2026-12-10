#include "EVETerminalProcessor.h"
#include "TerminalMemoryTTY.h"
#include "ShellIntegration.h"

static constexpr int virtualBlockSize { 65536 };
static constexpr int nullTerminatorBytes { 1 };
static constexpr int gridEventBytes { static_cast<int> (sizeof (juce::int32)
                                                        + sizeof (int64_t)) };

static jam::String getDefaultShell()
{
#if JUCE_WINDOWS
    return Id::defaultShellWindows.toString();
#else
    return jam::String { juce::SystemStats::getEnvironmentVariable (Id::shellVariable.toString().toJuceString(), Id::defaultShell.toString().toJuceString()) };
#endif
}

EVETerminalProcessor::EVETerminalProcessor (juce::AudioProcessor& processorToUse,
                                            jam::AudioModel& modelToUse)
    : processor (processorToUse)
    , model (modelToUse)
    , bypass (*model.getRawParameterValue (jam::String::toTag (Id::bypass).toJuceString()))
    , state (model.state.getOrCreateChildWithName (jam::Identifier::toType (Id::terminal).toJuceIdentifier(), nullptr))
{
    state.stopTimer();
    jam::ModelLayout::addParameters (
        state, *jam::MarkdownDocument::getOrCreate (files::parametersLayout));
    auto* const backgroundParameter { state.getParameter<jam::Parameter<int64_t>> (
        terminalTag, Id::background) };
    assert (backgroundParameter != nullptr and "EVETerminalProcessor::EVETerminalProcessor: the background parameter is registered");
    background.emplace (backgroundParameter->getRawValue());
    registerEvents();
    registerUserInterfaceGetters();
    registerChainEvents();
}

EVETerminalProcessor::~EVETerminalProcessor() = default;

jam::Model& EVETerminalProcessor::getModel() noexcept
{
    return state;
}

#if JAM_USING_PROFILER
juce::File EVETerminalProcessor::getManifestFile()
{
    return juce::File::getCurrentWorkingDirectory().getChildFile (
        juce::JUCEApplicationBase::getCommandLineParameterArray().getReference (0));
}
#endif

void EVETerminalProcessor::setState (juce::ValueTree newState)
{
    const auto restored { newState.getChildWithName (terminalTag.toJuceIdentifier()) };

    if (restored.isValid())
    {
        state.setValuesFrom (restored);
        newState.removeChild (restored, nullptr);
    }

    state.state.getParent().removeChild (state.state, nullptr);
    newState.appendChild (state.state, nullptr);
}

void EVETerminalProcessor::flush()
{
    const juce::MessageManagerLock messageManagerLock;

    state.flush();
}

#if JUCE_WINDOWS
juce::File EVETerminalProcessor::getRuntime (std::string_view program)
{
    const auto programText { jam::String { program }.toJuceString() };
    const std::array<juce::File, 2> runtimes {
        { juce::File { jam::ParameterManager::getInstance()->getDefaultValueForSettings (
              jam::String::toTag (Id::msysRuntime), Id::defaultMsysRuntime).toJuceString() },
         juce::File { jam::ParameterManager::getInstance()->getDefaultValueForSettings (
              jam::String::toTag (Id::cygwinRuntime), Id::defaultCygwinRuntime).toJuceString() } }
    };
    const auto runtime { std::find_if (runtimes.begin(),
                                       runtimes.end(),
                                       [&programText] (const juce::File& file)
                                       {
                                           return juce::File::isAbsolutePath (programText)
                                                  and juce::File { programText }
                                                          .getParentDirectory()
                                                          .getChildFile (file.getFileName())
                                                          .existsAsFile();
                                       }) };

    return runtime != runtimes.end() ? *runtime : juce::File {};
}
#endif

std::unique_ptr<jam::TerminalTTY>
EVETerminalProcessor::createTTY (std::string_view program, const juce::File& directory)
{
#if JUCE_WINDOWS
    const auto runtime { getRuntime (program) };
    std::unique_ptr<jam::TerminalTTY> platformTTY;

    if (runtime.getFullPathName().isNotEmpty())
    {
        platformTTY = std::make_unique<jam::TerminalCygwinTTY> (
            ShellIntegration::getOrCreateCygwinPty (directory), runtime);
    }
    else
    {
        auto windowsTTY { std::make_unique<jam::TerminalWindowsTTY>() };
        windowsTTY->setInputMode = [this] (int mode)
        {
            state.storeValue (terminalTag, Id::inputMode, mode);
        };
        windowsTTY->setOutputMode = [this] (int mode)
        {
            state.storeValue (terminalTag, Id::outputMode, mode);
        };
        platformTTY = std::move (windowsTTY);
    }
#else
    std::unique_ptr<jam::TerminalTTY> platformTTY { std::make_unique<jam::TerminalUnixTTY>() };
#endif

#if EVE_USING_REPLAY
    platformTTY = std::make_unique<TerminalMemoryTTY> (
        std::move (platformTTY),
        static_cast<int> (getProfilerTable()[jam::Identifier::toType (Id::recordCapacity).toJuceIdentifier()]));
#endif

    platformTTY->onBytesReady = [this] (int numSamples)
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::deviceClock };
#endif
        device.clock (numSamples);
    };

    return platformTTY;
}

void EVETerminalProcessor::registerEvents()
{
    for (const auto& id : { Id::applicationCursor,
                            Id::bracketedPaste,
                            Id::mouseSgr,
                            Id::cursorVisible,
                            Id::alternateScreen,
                            Id::isRecording,
                            Id::shellExited,
                            Id::syncOutput,
                            Id::autoWrap,
                            Id::originMode,
                            Id::insertMode,
                            Id::isWrapPending,
                            Id::mouseTracking,
                            Id::cursorShape,
                            Id::keyboardFlags,
                            Id::cursor,
                            Id::numPrompts,
                            Id::activeLink,
                            Id::keyboardFlagsInactive,
                            Id::numKeyboardModesNormal,
                            Id::numKeyboardModesAlternate,
                            Id::savedCursorNormal,
                            Id::savedCursorAlternate })
    {
        assert (state.getParameter<jam::Parameter<int>> (terminalTag, id) != nullptr and "EVETerminalProcessor::registerEvents: the int row is registered");
        auto& parameter { *state.getParameter<jam::Parameter<int>> (terminalTag, id) };

        events.add<int> (id,
                         [&parameter] (const jam::Identifier&, int value)
                         {
                             parameter.store (value);
                         });
    }

    events.add<const char*, int> (
        Id::command,
        [this] (const jam::Identifier&, const char* name, int size)
        {
            if (size > 0)
                addToLane (commands, Id::numCommands, name, size);
        });

    events.add<const char*, int> (
        Id::finderRequest,
        [this] (const jam::Identifier&, const char* request, int size)
        {
            addToLane (finderRequests, Id::numFinderRequests, request, size);
        });

    for (const auto& id : { Id::preview, Id::title, Id::foregroundProcess, Id::cwd })
        events.add<const char*, int> (
            id,
            [this] (const jam::Identifier& key, const char* path, int size)
            {
                state.storeValue (terminalTag, key, path, size);
            });

    registerImageEvents();
    registerGridEvents();
}

void EVETerminalProcessor::registerGridEvents()
{
    for (const auto& id : gridEventTypes)
        events.add<int64_t> (
            id,
            [this] (const jam::Identifier& key, int64_t line)
            {
                const auto index { static_cast<int> (std::distance (
                    gridEventTypes.begin(),
                    std::find (gridEventTypes.begin(), gridEventTypes.end(), key))) };

                assert (index < static_cast<int> (gridEventTypes.size()) and "EVETerminalProcessor::registerGridEvents: the index names a grid event type");

                if (gridEventBytes <= gridEvents.getFreeSpace())
                {
                    gridEvents.writeInt (index);
                    gridEvents.writeInt64 (line);
                    gridEvents.flush();
                    state.storeValue (
                        terminalTag,
                        Id::numGridEvents,
                        state.getParameter<jam::Parameter<int64_t>> (terminalTag, Id::numGridEvents)
                                ->getValue()
                            + 1);
                }
            });
}

void EVETerminalProcessor::registerImageEvents()
{
    events.add<int64_t> (Id::clipboard,
                         [this] (const jam::Identifier&, int64_t image)
                         {
                             state.storeValue (terminalTag, Id::pendingClipboard, image);
                         });

    for (const auto& id : { Id::previewBox,
                            Id::outputBlock,
                            Id::scrollingRegion,
                            Id::pen,
                            Id::savedPenNormal,
                            Id::savedPenAlternate,
                            Id::keyboardModesNormal,
                            Id::keyboardModesAlternate,
                            Id::syncStart,
                            Id::firstLine,
                            Id::endLine,
                            Id::closedLine,
                            Id::lineIndex,
                            Id::firstImage,
                            Id::endImage,
                            Id::imageIndex })
    {
        assert (state.getParameter<jam::Parameter<int64_t>> (terminalTag, id) != nullptr and "EVETerminalProcessor::registerImageEvents: the int64 row is registered");
        auto& parameter { *state.getParameter<jam::Parameter<int64_t>> (terminalTag, id) };

        events.add<int64_t> (id,
                             [&parameter] (const jam::Identifier&, int64_t value)
                             {
                                 parameter.store (value);
                             });
    }
}

void EVETerminalProcessor::applyCommands (
    const std::function<void (const jam::Identifier&)>& callback)
{
    applyToLane (commands, [&callback] (std::string_view name) { callback (jam::Identifier { name }); });
}

void EVETerminalProcessor::applyToLane (jam::ByteFIFO& lane, const std::function<void (std::string_view)>& callback)
{
    lane.applyPendingData (
        [&callback] (const char* data, int size)
        {
            const char* const end { data + size };
            const char* name { data };

            while (name < end)
            {
                const char* const terminator { std::find (
                    name, end, static_cast<char> (Chars::nullCharacter)) };

                assert (terminator != end and "EVETerminalProcessor::applyToLane: the lane holds a terminator");
                callback (std::string_view { name, static_cast<size_t> (terminator - name) });
                name = terminator + nullTerminatorBytes;
            }

            return size;
        });
}

void EVETerminalProcessor::addToLane (jam::ByteFIFO& lane, const jam::Identifier& countId, const char* data, int size)
{
    const auto numBytes { size + nullTerminatorBytes };

    if (numBytes <= lane.getFreeSpace())
    {
        lane.write (data, static_cast<size_t> (size));
        lane.writeByte (static_cast<char> (Chars::nullCharacter));
        lane.flush();
        state.storeValue (
            terminalTag,
            countId,
            state.getParameter<jam::Parameter<int>> (terminalTag, countId)
                    ->getValue()
                + 1);
    }
    else
    {
        assert (false and "EVETerminalProcessor::addToLane: the lane has room for the bytes");
    }
}

void EVETerminalProcessor::applyFinderRequests (const std::function<void (std::string_view)>& callback)
{
    applyToLane (finderRequests, callback);
}

void EVETerminalProcessor::setGridEvents()
{
    static const jam::Identifier listsType { jam::Identifier::toType (Id::gridStarts) };

    static const std::array<void (*) (juce::ValueTree&, int64_t),
                            std::tuple_size_v<decltype (gridEventTypes)>>
        listUpdates {
            { [] (juce::ValueTree& lists, int64_t line)
              {
                  lists.appendChild (
                      juce::ValueTree { Id::gridStart.toJuceIdentifier(), { { Id::value.toJuceIdentifier(), line } } }, nullptr);
                  lists.setProperty (Id::activeGridStart.toJuceIdentifier(), line, nullptr);
              }, [] (juce::ValueTree& lists, int64_t line)
              {
                  lists.removeChild (lists.getChildWithProperty (Id::value.toJuceIdentifier(), line), nullptr);
                  lists.setProperty (Id::activeGridStart.toJuceIdentifier(),
                                     lists.getChild (lists.getNumChildren() - 1)
                                         .getProperty (Id::value.toJuceIdentifier(), jam::ReflowDocument::noGridStart),
                                     nullptr);
              } }
    };

    auto lists { state.getOrCreateChildWithName (listsType) };

    gridEvents.applyPendingData (
        [this, &lists] (const char* data, int size)
        {
            for (int offset { 0 }; offset < size; offset += gridEventBytes)
            {
                const auto index { static_cast<size_t> (
                    juce::ByteOrder::littleEndianInt (data + offset)) };
                const auto line { static_cast<int64_t> (
                    juce::ByteOrder::littleEndianInt64 (data + offset + sizeof (juce::int32))) };

                listUpdates.at (index) (lists, line);
            }

            return size;
        });

    const auto firstLine { static_cast<int64_t> (state.state.getProperty (Id::firstLine.toJuceIdentifier())) };

    while (lists.getNumChildren() > 0
           and static_cast<int64_t> (lists.getChild (0).getProperty (Id::value.toJuceIdentifier())) < firstLine)
        lists.removeChild (0, nullptr);

    if (static_cast<int64_t> (
            lists.getProperty (Id::activeGridStart.toJuceIdentifier(), jam::ReflowDocument::noGridStart))
        < firstLine)
        lists.setProperty (
            Id::activeGridStart.toJuceIdentifier(),
            lists.getChild (0).getProperty (Id::value.toJuceIdentifier(), jam::ReflowDocument::noGridStart),
            nullptr);
}

void EVETerminalProcessor::registerUserInterfaceGetters()
{
    terminalGetters.add<jam::Swap& ()> (Id::swap, [this] (const jam::Identifier&) -> jam::Swap& { return swap; });
    terminalGetters.add<jam::FIFO& ()> (Id::liveSlots, [this] (const jam::Identifier&) -> jam::FIFO& { return liveSlots; });
    terminalGetters.add<const jam::Model& ()> (Id::terminal, [this] (const jam::Identifier&) -> const jam::Model& { return state; });
}

void EVETerminalProcessor::registerChainEvents()
{
    chainEvents[Id::terminalInput].add<const char*, int> (
        Id::write,
        [this] (const jam::Identifier&, const char* bytes, int size)
        {
            addInput (bytes, size);
        });
    chainEvents[Id::terminalInput].add (Id::vBlank, [this] (const jam::Identifier&)
    {
        state.flush();

        if (not static_cast<bool> (state.state.getProperty (Id::syncOutput.toJuceIdentifier())))
            triggerAsyncUpdate();

#if JAM_USING_PROFILER
        if (auto* profiler { jam::Profiler::getInstance() })
            profiler->drain();
#endif

        setPendingInput();
    });
}

void EVETerminalProcessor::addInput (const char* bytes, int size)
{
    const auto numBytes { pendingInput.isEmpty() ? jam::Math::min (input.getFreeSpace(), size) : 0 };

    if (numBytes > 0)
    {
        input.write (bytes, static_cast<size_t> (numBytes));
        input.flush();
    }

    pendingInput.append (std::string_view { bytes + numBytes, static_cast<size_t> (size - numBytes) });
    setPendingInput();
}

void EVETerminalProcessor::setPendingInput()
{
    const auto numBytes { jam::Math::min (
        input.getFreeSpace(), static_cast<int> (pendingInput.size() - pendingInputOffset)) };

    if (numBytes > 0)
    {
        input.write (pendingInput.data() + pendingInputOffset, static_cast<size_t> (numBytes));
        input.flush();
        pendingInputOffset += static_cast<size_t> (numBytes);

        if (pendingInputOffset == pendingInput.size())
        {
            pendingInput.clear();
            pendingInputOffset = 0;
        }
    }

    device.requestProcess();
}

void EVETerminalProcessor::setOpenCommand (std::string_view command, std::string_view path)
{
    jam::String line { command };

    jam::Codec::Utf8::appendEncoded (line, Chars::space);
    ShellIntegration::appendPath (line, jam::Strings::getView (state.state.getProperty (Id::shell.toJuceIdentifier()).toString()), path);
    jam::Codec::Utf8::appendEncoded (line, Chars::carriageReturn);
    addInput (line.data(), line.length());
}

void EVETerminalProcessor::setFinderReport (int status, std::string_view key, std::string_view selection)
{
    juce::MemoryOutputStream reply;
    jam::TerminalProcessor::setFinderReport (status, key, selection, reply);
    addInput (static_cast<const char*> (reply.getData()), static_cast<int> (reply.getDataSize()));
}

jam::String EVETerminalProcessor::getQuotedPaths (const jam::Strings& paths) const
{
    const auto shell { jam::String { state.state.getProperty (Id::shell.toJuceIdentifier()).toString() } };
    jam::String text;

    for (int index { 0 }; index < paths.size(); ++index)
    {
        if (text.isNotEmpty())
            jam::Codec::Utf8::appendEncoded (text, Chars::space);

        ShellIntegration::appendPath (text, shell, paths.getView (index));
    }

    return text;
}

bool EVETerminalProcessor::writePendingData()
{
    const auto hasImages { images.getNumReady() > 0 };

#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::swapHistoryLines };
#endif
    return swap.writeFromRows (
               terminalBuffer,
               images,
               events,
               *state.getRawParameterValue<int64_t> (terminalTag, Id::heldLine),
               *state.getRawParameterValue<int64_t> (terminalTag, Id::heldImage))
               > 0
           or hasImages;
}

void EVETerminalProcessor::handleAsyncUpdate()
{
    const auto image {
        state.getParameter<jam::Parameter<int64_t>> (terminalTag, Id::pendingClipboard)->getValue()
    };

    if (writePendingData())
        device.requestProcess();

    state.storeValue (terminalTag, Id::clipboard, static_cast<int64_t> (image));
}

void EVETerminalProcessor::copyToClipboard (int64_t image)
{
    const auto heldImage { state.getRawParameterValue<int64_t> (terminalTag, Id::heldImage)
                               ->load (std::memory_order_seq_cst) };

    state.storeValue (
        terminalTag,
        Id::heldImage,
        static_cast<int64_t> (heldImage >= 0 ? jam::Math::min (heldImage, image) : image));

    swap.setImageData (image,
                       *state.getRawParameterValue<int64_t> (terminalTag, Id::firstImage),
                       *state.getRawParameterValue<int64_t> (terminalTag, Id::endImage),
                       *state.getRawParameterValue<int64_t> (terminalTag, Id::imageIndex),
                       [] (const void* data, size_t size, jam::ImageEncoding)
                       {
                           juce::SystemClipboard::copyTextToClipboard (juce::String::fromUTF8 (
                               static_cast<const char*> (data), static_cast<int> (size)));
                       });

    state.storeValue (terminalTag, Id::heldImage, static_cast<int64_t> (heldImage));
}

int EVETerminalProcessor::getHistoryCapacity() const
{
    return static_cast<int> (
        jam::Model::getChildWithID (model.state, jam::String::toTag (Id::historyCapacity).toJuceString())
            .getProperty (Id::value.toJuceIdentifier()));
}

jam::TerminalWinsize EVETerminalProcessor::getWinsize() const
{
    return jam::TerminalWinsize::unpack (static_cast<int64_t> (
        state.getParameter<jam::Parameter<int64_t>> (terminalTag, Id::winsize)->getValue()));
}

void EVETerminalProcessor::prepare()
{
    JUCE_ASSERT_MESSAGE_THREAD

    static constexpr double virtualSampleRate { 48000.0 };

    device.stop();

    if (const auto winsize { getWinsize() }; winsize.isValid())
    {
        if (tty == nullptr)
        {
            const auto vblankMilliseconds { juce::RelativeTime::seconds (
                                                1.0 / jam::CpuGraphicsEngine::getRefreshRateHz())
                                                .inSeconds()
                                            * 1000.0 };
            openTTY (vblankMilliseconds, winsize);

            if (tty != nullptr)
            {
                ttyResize.onWork = [this]
                {
                    tty->setWinsize (getWinsize());
                };
                ttyResize.open (device.getContext());
            }
        }

        if (tty != nullptr)
        {
            {
#if JAM_USING_PROFILER
                const jam::Profiler::Zone zone { Id::deviceOpen };
#endif
                device.open ({}, {}, virtualSampleRate, tty->getDefaultBufferSize());
            }
#if JAM_USING_PROFILER
            const jam::Profiler::Zone zone { Id::deviceStart };
#endif
            start();
        }
    }
}

void EVETerminalProcessor::start()
{
    device.start (this);
    device.requestProcess();
}

void EVETerminalProcessor::releaseResources()
{
    device.stop();
    cancelPendingUpdate();
    device.close();
}

void EVETerminalProcessor::audioDeviceIOCallbackWithContext (
    const float* const*,
    int,
    float* const*,
    int,
    int,
    const juce::AudioIODeviceCallbackContext&)
{
    process();
}

void EVETerminalProcessor::audioDeviceAboutToStart (juce::AudioIODevice*)
{
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::queuesPrepare };
#endif
        input.prepare (virtualBlockSize);
        commands.prepare (virtualBlockSize);
        finderRequests.prepare (virtualBlockSize);
        gridEvents.prepare (virtualBlockSize);
        terminalProcessor.prepare (virtualBlockSize);
    }

    if (const auto winsize { getWinsize() }; winsize.isValid())
        prepare (winsize, getHistoryCapacity());
}

void EVETerminalProcessor::audioDeviceStopped() {}

void EVETerminalProcessor::openTTY (double maximumPeriodMilliseconds, jam::TerminalWinsize winsize)
{
    const auto directory { jam::ParameterManager::getInstance()
                               ->getUserSettings()
                               .getParentDirectory()
                               .getParentDirectory()
                               .getChildFile (files::shellIntegrationDirectory.toString().toJuceString()) };

#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::ttyOpen };

    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
    {
        const auto profilerTable { getProfilerTable() };
        const auto program { jam::String { profilerTable[jam::Identifier::toType (Id::shell).toJuceIdentifier()].toString() } };

        ShellIntegration::addShellScripts (directory);
        tty = createTTY (program, directory);

        const auto isOpen { tty->open (device.getContext(),
                                       maximumPeriodMilliseconds,
                                       winsize.toCellRect(),
                                       program,
                                       jam::Strings::getView (profilerTable[jam::Identifier::toType (Id::args).toJuceIdentifier()].toString()),
                                       jam::Strings::getView (getManifestFile().getParentDirectory().getFullPathName())) };

        const auto startUrl { jam::String { juce::URL { getManifestFile().getParentDirectory() }.toString (
            false) } };

        state.storeValue (terminalTag,
                          Id::cwd,
                          startUrl.data(),
                          startUrl.length());
        state.storeValue (terminalTag,
                          Id::shell,
                          program.data(),
                          program.length());
        if (not isOpen)
        {
            state.storeValue (terminalTag, Id::shellExited, 1);
            tty.reset();
        }
    }
    else
#endif
    {
        const auto shellTokens (jam::Strings::fromTokens (getShell(), true));
        const auto program { shellTokens.at (0).unquoted() };
        const auto arguments { shellTokens.joinIntoString (
            jam::String::charToString (Chars::space), 1) };

        ShellIntegration::addShellScripts (directory);

        const juce::URL cwd { state.state.getProperty (Id::cwd.toJuceIdentifier()).toString() };
        const auto startDirectory { cwd.isLocalFile() ? cwd.getLocalFile()
                                                      : ShellIntegration::getStartDirectory() };
        const auto startUrl { jam::String { juce::URL { startDirectory }.toString (false) } };

        state.storeValue (terminalTag,
                          Id::cwd,
                          startUrl.data(),
                          startUrl.length());

        const auto openShell =
            [this, maximumPeriodMilliseconds, winsize, &directory, &startDirectory] (
                std::string_view shell, std::string_view shellArguments) -> bool
        {
            tty = createTTY (shell, directory);

            return tty->open (device.getContext(),
                              maximumPeriodMilliseconds,
                              winsize.toCellRect(),
                              shell,
                              (jam::String { shellArguments } + jam::String::charToString (Chars::space)
                               + ShellIntegration::getShellArguments (shell, directory))
                                  .trim(),
                              jam::Strings::getView (startDirectory.getFullPathName()),
                              ShellIntegration::getShellEnvironment (shell, directory));
        };

        const auto isOpen { openShell (program, arguments) };
#if JUCE_WINDOWS
        const std::array<jam::String, 2> fallbackShells { Id::powershellProgram.toString(),
                                                          Id::commandPromptProgram.toString() };
#else
        const std::array<jam::String, 0> fallbackShells {};
#endif
        const auto fallbackShell { isOpen
                                       ? fallbackShells.end()
                                       : std::find_if (fallbackShells.begin(),
                                                       fallbackShells.end(),
                                                       [&openShell] (const jam::String& shellName)
                                                       {
                                                           return openShell (shellName, {});
                                                       }) };
        const auto isFallbackOpen { fallbackShell != fallbackShells.end() };
        const auto runningShell { isFallbackOpen ? *fallbackShell : program };
        const auto missingShell { isFallbackOpen ? program : jam::String {} };

        state.storeValue (terminalTag,
                          Id::shell,
                          runningShell.data(),
                          runningShell.length());
        state.storeValue (terminalTag,
                          Id::shellNotFound,
                          missingShell.data(),
                          missingShell.length());
        if (not isOpen and not isFallbackOpen)
        {
            state.storeValue (terminalTag, Id::shellExited, 1);
            tty.reset();
        }
    }
}

#if JAM_USING_PROFILER
juce::ValueTree EVETerminalProcessor::getProfilerTable() const
{
    juce::File manifestFile;

    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
        manifestFile = getManifestFile();
    else
        dynamic_cast<const jam::ENAXClientExtensions&> (processor).applyRule (
            Id::manifestFile,
            [] (juce::File&)
            {
            },
            manifestFile);

    if (const auto document { jam::ConfigDocument::parse (
            jam::String { manifestFile.loadFileAsString() }, jam::String { manifestFile.getFullPathName() }) };
        document != nullptr)
        return document->getValueTree (Id::manifest)
            .getChildWithName (jam::Identifier::toType (Id::profiler).toJuceIdentifier());

    return {};
}
#endif

jam::String EVETerminalProcessor::getShell() const
{
#if JAM_USING_PROFILER
    return jam::String { getProfilerTable()
                             .getProperty (jam::Identifier::toType (Id::shell).toJuceIdentifier(), getDefaultShell().toJuceString())
                             .toString() };
#else
    return jam::ParameterManager::getInstance()->getDefaultValueForSettings (
        jam::String::toTag (Id::shell), getDefaultShell());
#endif
}

void EVETerminalProcessor::prepare (jam::TerminalWinsize winsize, int historyCapacity)
{
    handleUpdateNow();
    terminalProcessor.setWinsize (winsize, terminalBuffer);
    handleUpdateNow();

    const auto blocksPerVblank { jam::Math::max (
        1,
        static_cast<int> (std::ceil (device.getCurrentSampleRate() / virtualBlockSize
                                     / jam::CpuGraphicsEngine::getRefreshRateHz()))) };

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::bufferPrepare };
#endif
        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone rowsZone { Id::rowsPrepare };
#endif
            terminalBuffer.prepare (
                winsize.cols, winsize.rows, blocksPerVblank * virtualBlockSize + winsize.rows);
        }
        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone swapZone { Id::swapPrepare };
#endif
            swap.prepare (terminalBuffer.getNumBytes(), terminalBuffer.getNumRowBytes());
        }
        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone resetZone { Id::processorReset };
#endif
            terminalProcessor.reset (terminalBuffer, images, winsize, events);
        }
        swap.setCapacity (historyCapacity, events);
        handleUpdateNow();
    }

    ttyResize.submit();
    flush();
}

void EVETerminalProcessor::process() noexcept
{
    if (jam::Math::exactlyEqual (bypass.load(), 0.0f))
    {
        tty->write (input);

        const auto backgroundColour { static_cast<uint32_t> (
            background->get().load (std::memory_order_relaxed)) };

        while (terminalProcessor.process (*tty,
                                          terminalBuffer,
                                          swap,
                                          images,
                                          liveSlots,
                                          backgroundColour,
                                          events))
        {
        }
    }
}

void EVETerminalProcessor::clearHistory()
{
    JUCE_ASSERT_MESSAGE_THREAD

    device.stop();
    handleUpdateNow();
    terminalProcessor.clear (terminalBuffer);
    prepare();
}

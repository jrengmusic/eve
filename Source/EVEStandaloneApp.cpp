#if JAM_PLUGIN_BUILD_STANDALONE
#include "EVEStandaloneApp.h"
#if JAM_USING_PROFILER
#include "EVETerminalProcessor.h"
#endif

EVEStandaloneApp::MainWindow::MainWindow (std::unique_ptr<jam::AudioProcessorEditor> editor, std::string_view name)
    : jam::Window (std::move (editor), name, false, true)
{
    auto* constrainer { dynamic_cast<jam::ComponentBoundsConstrainer*> (getContentComponent()) };
    EXPECT (constrainer != nullptr);

    setConstrainer (constrainer);
    setVisible (true);
}

EVEStandaloneApp::MainWindow::~MainWindow()
{
    setConstrainer (nullptr);
}

void EVEStandaloneApp::MainWindow::focusGained (FocusChangeType)
{
    getContentComponent()->grabKeyboardFocus();
}

void EVEStandaloneApp::MainWindow::resizeStart()
{
    getConstrainer()->resizeStart();
}

void EVEStandaloneApp::MainWindow::resizeEnd()
{
    getConstrainer()->resizeEnd();
}

const jam::String EVEStandaloneApp::getApplicationName()
{
    return jam::String { ProjectInfo::projectName };
}

const jam::String EVEStandaloneApp::getApplicationVersion()
{
    return jam::String { ProjectInfo::versionString };
}

void EVEStandaloneApp::initialise (const jam::String&)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::standaloneInitialise };
#endif

    processor = jam::createPluginFilterOfType (jam::AudioProcessor::WrapperType::standalone);

    const auto encodedState { settings.getValue (Id::pluginState) };
    jam::MemoryBlock state;
    jam::Codec::Base64::applyToBytes (encodedState, {}, [&state] (uint8_t byte) { state.append (&byte, 1); });

    if (state.getSize() > 0)
        processor->setStateInformation (state.getData(), static_cast<int> (state.getSize()));

    processor->prepareToPlay (processor->getSampleRate(), processor->getBlockSize());
    mainWindow = std::make_unique<MainWindow> (processor->createEditor(), getApplicationName());
}

void EVEStandaloneApp::systemRequestedQuit()
{
    const auto state (processor->getStateInformation());
    jam::String encodedState;
    jam::Codec::Base64::appendEncoded (encodedState, std::string_view { static_cast<const char*> (state.getData()), state.getSize() });
    settings.setValue (Id::pluginState, encodedState);
    [[maybe_unused]] const auto isSaved { settings.saveIfNeeded() };
    EXPECT (isSaved);
    quit();
}

void EVEStandaloneApp::shutdown()
{
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::standaloneShutdown };
#endif
        mainWindow.reset();
        processor->releaseResources();
        processor.reset();
    }
#if JAM_USING_PROFILER
    profiler->drain();
    profiler->writeSamples (EVETerminalProcessor::getManifestFile(), jam::Identifier::toType (jam::Identifier { ProjectInfo::projectName }));
#endif
}

START_JAM_APPLICATION (EVEStandaloneApp)

#endif

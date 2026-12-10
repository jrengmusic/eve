#if JucePlugin_Build_Standalone
#include "EVEStandaloneApp.h"
#include "EVETerminalProcessor.h"

EVEStandaloneApp::MainWindow::MainWindow (std::unique_ptr<juce::Component> editor, std::string_view name)
    : jam::Window (std::make_unique<jam::JuceComponent> (std::move (editor)), name, false, true)
{
    assert (getEditor() != nullptr and "EVEStandaloneApp::MainWindow::MainWindow: the window holds the editor");

    setVisible (true);
}

EVEStandaloneApp::MainWindow::~MainWindow()
{
    getEditor()->processor.editorBeingDeleted (getEditor());

    clearContentComponent();
}

void EVEStandaloneApp::MainWindow::focusGained (FocusChangeType)
{
    getContentComponent()->grabKeyboardFocus();
}

void EVEStandaloneApp::MainWindow::resizeStart()
{
    getEditor()->getConstrainer()->resizeStart();
}

void EVEStandaloneApp::MainWindow::resizeEnd()
{
    getEditor()->getConstrainer()->resizeEnd();
}

juce::AudioProcessorEditor* EVEStandaloneApp::MainWindow::getEditor() const noexcept
{
    return dynamic_cast<juce::AudioProcessorEditor*> (&static_cast<jam::JuceComponent*> (getContentComponent())->getContent());
}

const juce::String EVEStandaloneApp::getApplicationName() { return ProjectInfo::projectName; }

const juce::String EVEStandaloneApp::getApplicationVersion() { return ProjectInfo::versionString; }

bool EVEStandaloneApp::moreThanOneInstanceAllowed() { return true; }

void EVEStandaloneApp::initialise (const juce::String&)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::standaloneInitialise };
#endif
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone engineZone { Id::graphicsEngine };
#endif
        jam::VulkanGraphicsEngine::getOrCreate();
    }

    processor = juce::createPluginFilterOfType (juce::AudioProcessor::wrapperType_Standalone);

    juce::MemoryBlock state;

    if (state.fromBase64Encoding (settings.getValue (Id::pluginState.toString().toJuceString())) and state.getSize() > 0)
        processor->setStateInformation (state.getData(), static_cast<int> (state.getSize()));

    processor->prepareToPlay (processor->getSampleRate(), processor->getBlockSize());
    mainWindow = std::make_unique<MainWindow> (std::unique_ptr<juce::Component> (processor->createEditorAndMakeActive()), jam::String { getApplicationName() });
}

void EVEStandaloneApp::systemRequestedQuit()
{
    juce::MemoryBlock state;
    processor->getStateInformation (state);
    settings.setValue (Id::pluginState.toString().toJuceString(), state.toBase64Encoding());
    quit();
}

void EVEStandaloneApp::shutdown()
{
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::standaloneShutdown };
#endif
        mainWindow = nullptr;
        processor->releaseResources();
        processor = nullptr;
    }
#if JAM_USING_PROFILER
    profiler->drain();
    profiler->writeSamples (EVETerminalProcessor::getManifestFile(), jam::Identifier::toType (jam::Identifier { ProjectInfo::projectName }));
#endif
}

juce::JUCEApplicationBase* juce_CreateApplication() { return new EVEStandaloneApp(); }

#endif

/*******************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
********************************************************************************/

/**
 * @file Identifiers.h
 * @brief Product identifier vocabulary.
 */

#pragma once

namespace Id
{
/*_____________________________________________________________________________*/

/** @brief Product identifier and name-string vocabulary — branding, buttons, view component types, and images — not already carried by jam. */

extern const juce::Identifier args;
extern const juce::Identifier recordCapacity;
extern const juce::Identifier button;
extern const juce::Identifier numCommands;
extern const juce::Identifier numFinderRequests;
extern const juce::Identifier numGridEvents;
extern const juce::Identifier deviceClock;
extern const juce::Identifier launchPrompt;
extern const juce::Identifier processorLayout;
extern const juce::Identifier processorEditor;
extern const juce::Identifier ttyOpen;
extern const juce::Identifier deviceOpen;
extern const juce::Identifier deviceStart;
extern const juce::Identifier queuesPrepare;
extern const juce::Identifier bufferPrepare;
extern const juce::Identifier rowsPrepare;
extern const juce::Identifier swapPrepare;
extern const juce::Identifier processorReset;
extern const juce::Identifier standaloneInitialise;
extern const juce::Identifier standaloneShutdown;
extern const juce::Identifier graphicsEngine;
extern const juce::Identifier processorPrepare;
extern const juce::Identifier processorRelease;
extern const juce::Identifier processorDelete;
extern const juce::Identifier editorDelete;
extern const juce::Identifier historyCapacity;
extern const juce::Identifier openWith;
extern const juce::Identifier pluginState;
extern const juce::Identifier imagePreviewComponent;
extern const juce::Identifier profiler;
extern const juce::Identifier runtime;
extern const juce::Identifier selector;
extern const juce::Identifier shell;
extern const juce::Identifier shellIntegration;
extern const juce::Identifier msysRuntime;
extern const juce::Identifier cygwinRuntime;
extern const juce::Identifier shellNotFound;
extern const juce::Identifier startDirectory;
extern const juce::Identifier zoom;
extern const juce::Identifier zoomStep;
extern const juce::Identifier finderDirectory;
extern const juce::Identifier finderRows;
extern const juce::String     failNoOpenFile;
extern const juce::String     failShellExited;
extern const juce::String     failShellNotFound;
extern const juce::String     shellVariable;
extern const juce::String     cacheName;
extern const juce::String     defaultShell;
extern const juce::String     defaultShellWindows;
extern const juce::String     defaultMsysRuntime;
extern const juce::String     defaultCygwinRuntime;
extern const juce::String     powershellProgram;
extern const juce::String     commandPromptProgram;

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id
namespace map
{
/*_____________________________________________________________________________*/

/**
 * @brief EVE command-id to command-name map.
 *
 * Maps each command-id ordinal to the command name a config `keys` row uses.
 * The key is the juce::CommandID; the value is the row key.
 */
struct CommandId : public jam::Bimap<int, juce::Identifier>
{
    CommandId() : jam::Bimap<int, juce::Identifier> { {
            { markdown,  juce::Identifier { "markdown" } },
            { zoomIn,    juce::Identifier { "zoomIn" } },
            { zoomOut,   juce::Identifier { "zoomOut" } },
            { zoomReset, juce::Identifier { "zoomReset" } },
            { settings,  juce::Identifier { "settings" } },
            { open,      juce::Identifier { "open" } },
            { listDown,  juce::Identifier { "listDown" } },
            { listUp,    juce::Identifier { "listUp" } },
            { finder,    juce::Identifier { "finder" } },
    } } {}

    enum value : int
    {
        markdown  = 0x4600029,
        zoomIn    = 0x460002b,
        zoomOut   = 0x460002c,
        zoomReset = 0x460002d,
        settings  = 0x460002e,
        open      = 0x460002f,
        listDown  = 0x4600030,
        listUp    = 0x4600031,
        finder    = 0x4600032,
    };

    static CommandId* getInstance() noexcept
    {
        return jam::SharedInstance<CommandId>::getInstance();
    }
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map

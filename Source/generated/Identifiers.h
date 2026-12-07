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

extern const jam::Identifier args;
extern const jam::Identifier recordCapacity;
extern const jam::Identifier button;
extern const jam::Identifier numCommands;
extern const jam::Identifier numFinderRequests;
extern const jam::Identifier numGridEvents;
extern const jam::Identifier deviceClock;
extern const jam::Identifier launchPrompt;
extern const jam::Identifier processorLayout;
extern const jam::Identifier processorEditor;
extern const jam::Identifier ttyOpen;
extern const jam::Identifier deviceOpen;
extern const jam::Identifier deviceStart;
extern const jam::Identifier queuesPrepare;
extern const jam::Identifier bufferPrepare;
extern const jam::Identifier rowsPrepare;
extern const jam::Identifier swapPrepare;
extern const jam::Identifier processorReset;
extern const jam::Identifier standaloneInitialise;
extern const jam::Identifier standaloneShutdown;
extern const jam::Identifier graphicsEngine;
extern const jam::Identifier processorPrepare;
extern const jam::Identifier processorRelease;
extern const jam::Identifier processorDelete;
extern const jam::Identifier editorDelete;
extern const jam::Identifier historyCapacity;
extern const jam::Identifier openWith;
extern const jam::Identifier pluginState;
extern const jam::Identifier imagePreviewComponent;
extern const jam::Identifier profiler;
extern const jam::Identifier runtime;
extern const jam::Identifier selector;
extern const jam::Identifier shell;
extern const jam::Identifier shellIntegration;
extern const jam::Identifier msysRuntime;
extern const jam::Identifier cygwinRuntime;
extern const jam::Identifier shellNotFound;
extern const jam::Identifier startDirectory;
extern const jam::Identifier zoom;
extern const jam::Identifier zoomStep;
extern const jam::Identifier finderDirectory;
extern const jam::Identifier finderRows;
extern const jam::Identifier failNoOpenFile;
extern const jam::Identifier failShellExited;
extern const jam::Identifier failShellNotFound;
extern const jam::Identifier shellVariable;
extern const jam::Identifier cacheName;
extern const jam::Identifier defaultShell;
extern const jam::Identifier defaultShellWindows;
extern const jam::Identifier defaultMsysRuntime;
extern const jam::Identifier defaultCygwinRuntime;
extern const jam::Identifier powershellProgram;
extern const jam::Identifier commandPromptProgram;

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
struct CommandId : public jam::Bimap<int, jam::Identifier>
{
    CommandId() : jam::Bimap<int, jam::Identifier> { {
            { markdown,  jam::Identifier { "markdown" } },
            { zoomIn,    jam::Identifier { "zoomIn" } },
            { zoomOut,   jam::Identifier { "zoomOut" } },
            { zoomReset, jam::Identifier { "zoomReset" } },
            { settings,  jam::Identifier { "settings" } },
            { open,      jam::Identifier { "open" } },
            { listDown,  jam::Identifier { "listDown" } },
            { listUp,    jam::Identifier { "listUp" } },
            { finder,    jam::Identifier { "finder" } },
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

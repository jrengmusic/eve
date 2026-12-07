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

#include <JuceHeader.h>
#include "Identifiers.h"

namespace Id
{
/*_____________________________________________________________________________*/

/** @brief Product identifier and name-string vocabulary — branding, buttons, view component types, and images — not already carried by jam. */

    const jam::Identifier args                  { "args" };
    const jam::Identifier recordCapacity        { "recordCapacity" };
    const jam::Identifier button                { "button" };
    const jam::Identifier numCommands           { "numCommands" };
    const jam::Identifier numFinderRequests     { "numFinderRequests" };
    const jam::Identifier numGridEvents         { "numGridEvents" };
    const jam::Identifier deviceClock           { "deviceClock" };
    const jam::Identifier launchPrompt          { "launchPrompt" };
    const jam::Identifier processorLayout       { "processorLayout" };
    const jam::Identifier processorEditor       { "processorEditor" };
    const jam::Identifier ttyOpen               { "ttyOpen" };
    const jam::Identifier deviceOpen            { "deviceOpen" };
    const jam::Identifier deviceStart           { "deviceStart" };
    const jam::Identifier queuesPrepare         { "queuesPrepare" };
    const jam::Identifier bufferPrepare         { "bufferPrepare" };
    const jam::Identifier rowsPrepare           { "rowsPrepare" };
    const jam::Identifier swapPrepare           { "swapPrepare" };
    const jam::Identifier processorReset        { "processorReset" };
    const jam::Identifier standaloneInitialise  { "standaloneInitialise" };
    const jam::Identifier standaloneShutdown    { "standaloneShutdown" };
    const jam::Identifier graphicsEngine        { "graphicsEngine" };
    const jam::Identifier processorPrepare      { "processorPrepare" };
    const jam::Identifier processorRelease      { "processorRelease" };
    const jam::Identifier processorDelete       { "processorDelete" };
    const jam::Identifier editorDelete          { "editorDelete" };
    const jam::Identifier historyCapacity       { "historyCapacity" };
    const jam::Identifier openWith              { "openWith" };
    const jam::Identifier pluginState           { "pluginState" };
    const jam::Identifier imagePreviewComponent { "imagePreviewComponent" };
    const jam::Identifier profiler              { "profiler" };
    const jam::Identifier runtime               { "runtime" };
    const jam::Identifier selector              { "selector" };
    const jam::Identifier shell                 { "shell" };
    const jam::Identifier shellIntegration      { "shellIntegration" };
    const jam::Identifier msysRuntime           { "msysRuntime" };
    const jam::Identifier cygwinRuntime         { "cygwinRuntime" };
    const jam::Identifier shellNotFound         { "shellNotFound" };
    const jam::Identifier startDirectory        { "startDirectory" };
    const jam::Identifier zoom                  { "zoom" };
    const jam::Identifier zoomStep              { "zoomStep" };
    const jam::Identifier finderDirectory       { "finderDirectory" };
    const jam::Identifier finderRows            { "finderRows" };
    const jam::Identifier failNoOpenFile        { "open with: no file " };
    const jam::Identifier failShellExited       { "shell exited" };
    const jam::Identifier failShellNotFound     { "shell not found: " };
    const jam::Identifier shellVariable         { "SHELL" };
    const jam::Identifier cacheName             { "eve" };
    const jam::Identifier defaultShell          { "/bin/zsh" };
    const jam::Identifier defaultShellWindows   { "C:/msys64/usr/bin/zsh.exe -l" };
    const jam::Identifier defaultMsysRuntime    { "C:/msys64/usr/bin/msys-2.0.dll" };
    const jam::Identifier defaultCygwinRuntime  { "C:/cygwin64/bin/cygwin1.dll" };
    const jam::Identifier powershellProgram     { "powershell.exe" };
    const jam::Identifier commandPromptProgram  { "cmd.exe" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id

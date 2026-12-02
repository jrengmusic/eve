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

    const juce::Identifier args                  { juce::String::fromUTF8 ("args") };
    const juce::Identifier recordCapacity        { juce::String::fromUTF8 ("recordCapacity") };
    const juce::Identifier button                { juce::String::fromUTF8 ("button") };
    const juce::Identifier numCommands           { juce::String::fromUTF8 ("numCommands") };
    const juce::Identifier numFinderRequests     { juce::String::fromUTF8 ("numFinderRequests") };
    const juce::Identifier numGridEvents         { juce::String::fromUTF8 ("numGridEvents") };
    const juce::Identifier deviceClock           { juce::String::fromUTF8 ("deviceClock") };
    const juce::Identifier launchPrompt          { juce::String::fromUTF8 ("launchPrompt") };
    const juce::Identifier processorLayout       { juce::String::fromUTF8 ("processorLayout") };
    const juce::Identifier processorEditor       { juce::String::fromUTF8 ("processorEditor") };
    const juce::Identifier ttyOpen               { juce::String::fromUTF8 ("ttyOpen") };
    const juce::Identifier deviceOpen            { juce::String::fromUTF8 ("deviceOpen") };
    const juce::Identifier deviceStart           { juce::String::fromUTF8 ("deviceStart") };
    const juce::Identifier queuesPrepare         { juce::String::fromUTF8 ("queuesPrepare") };
    const juce::Identifier bufferPrepare         { juce::String::fromUTF8 ("bufferPrepare") };
    const juce::Identifier rowsPrepare           { juce::String::fromUTF8 ("rowsPrepare") };
    const juce::Identifier swapPrepare           { juce::String::fromUTF8 ("swapPrepare") };
    const juce::Identifier processorReset        { juce::String::fromUTF8 ("processorReset") };
    const juce::Identifier standaloneInitialise  { juce::String::fromUTF8 ("standaloneInitialise") };
    const juce::Identifier standaloneShutdown    { juce::String::fromUTF8 ("standaloneShutdown") };
    const juce::Identifier graphicsEngine        { juce::String::fromUTF8 ("graphicsEngine") };
    const juce::Identifier processorPrepare      { juce::String::fromUTF8 ("processorPrepare") };
    const juce::Identifier processorRelease      { juce::String::fromUTF8 ("processorRelease") };
    const juce::Identifier processorDelete       { juce::String::fromUTF8 ("processorDelete") };
    const juce::Identifier editorDelete          { juce::String::fromUTF8 ("editorDelete") };
    const juce::Identifier historyCapacity       { juce::String::fromUTF8 ("historyCapacity") };
    const juce::Identifier openWith              { juce::String::fromUTF8 ("openWith") };
    const juce::Identifier pluginState           { juce::String::fromUTF8 ("pluginState") };
    const juce::Identifier imagePreviewComponent { juce::String::fromUTF8 ("imagePreviewComponent") };
    const juce::Identifier profiler              { juce::String::fromUTF8 ("profiler") };
    const juce::Identifier runtime               { juce::String::fromUTF8 ("runtime") };
    const juce::Identifier selector              { juce::String::fromUTF8 ("selector") };
    const juce::Identifier shell                 { juce::String::fromUTF8 ("shell") };
    const juce::Identifier shellIntegration      { juce::String::fromUTF8 ("shellIntegration") };
    const juce::Identifier msysRuntime           { juce::String::fromUTF8 ("msysRuntime") };
    const juce::Identifier cygwinRuntime         { juce::String::fromUTF8 ("cygwinRuntime") };
    const juce::Identifier shellNotFound         { juce::String::fromUTF8 ("shellNotFound") };
    const juce::Identifier startDirectory        { juce::String::fromUTF8 ("startDirectory") };
    const juce::Identifier zoom                  { juce::String::fromUTF8 ("zoom") };
    const juce::Identifier zoomStep              { juce::String::fromUTF8 ("zoomStep") };
    const juce::Identifier finderDirectory       { juce::String::fromUTF8 ("finderDirectory") };
    const juce::Identifier finderRows            { juce::String::fromUTF8 ("finderRows") };
    const juce::String     failNoOpenFile        { juce::String::fromUTF8 ("open with: no file ") };
    const juce::String     failShellExited       { juce::String::fromUTF8 ("shell exited") };
    const juce::String     failShellNotFound     { juce::String::fromUTF8 ("shell not found: ") };
    const juce::String     shellVariable         { juce::String::fromUTF8 ("SHELL") };
    const juce::String     cacheName             { juce::String::fromUTF8 ("eve") };
    const juce::String     defaultShell          { juce::String::fromUTF8 ("/bin/zsh") };
    const juce::String     defaultShellWindows   { juce::String::fromUTF8 ("C:/msys64/usr/bin/zsh.exe -l") };
    const juce::String     defaultMsysRuntime    { juce::String::fromUTF8 ("C:/msys64/usr/bin/msys-2.0.dll") };
    const juce::String     defaultCygwinRuntime  { juce::String::fromUTF8 ("C:/cygwin64/bin/cygwin1.dll") };
    const juce::String     powershellProgram     { juce::String::fromUTF8 ("powershell.exe") };
    const juce::String     commandPromptProgram  { juce::String::fromUTF8 ("cmd.exe") };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id

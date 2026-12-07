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
#include "Files.h"

namespace files
{
/*_____________________________________________________________________________*/

/**
 * @brief Product layout file names.
 *
 * Each constant is the literal file name of an embedded layout resource,
 * resolved against the binary-data / asset search path at load time.
 */

    const jam::Identifier viewLayout                 { "default-eve.md" };
    const jam::Identifier settingsLayout             { "SettingsLayout.html" };
    const jam::Identifier parametersLayout           { "parameters.md" };
    const jam::Identifier profileReport              { "profile.md" };
    const jam::Identifier markdownSettingsDirectory  { JUCE_STRINGIFY (CAST_CONFIG_DIRECTORY) };
    const jam::Identifier markdownSettingsFileName   { "eve/display.md" };
    const jam::Identifier standaloneSettingsFileName { "EVE.settings" };
    const jam::Identifier upNormal                   { "up_normal.svg" };
    const jam::Identifier upOver                     { "up_over.svg" };
    const jam::Identifier upDown                     { "up_down.svg" };
    const jam::Identifier downNormal                 { "down_normal.svg" };
    const jam::Identifier downOver                   { "down_over.svg" };
    const jam::Identifier downDown                   { "down_down.svg" };
    const jam::Identifier shellIntegrationDirectory  { "shell" };
    const jam::Identifier zshEnvironment             { "zsh_zshenv.zsh" };
    const jam::Identifier zshIntegration             { "zsh_integration.zsh" };
    const jam::Identifier bashIntegration            { "bash_integration.bash" };
    const jam::Identifier powershellIntegration      { "powershell_integration.ps1" };
    const jam::Identifier shellCommand               { "eve" };
    const jam::Identifier cygwinPtyStamp             { ".cygwin-pty-stamp" };
    const jam::Identifier archiveExtension           { "zip" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files

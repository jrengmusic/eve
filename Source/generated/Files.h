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

#pragma once

namespace files
{
/*_____________________________________________________________________________*/

/**
 * @brief Product layout file names.
 *
 * Each constant is the literal file name of an embedded layout resource,
 * resolved against the binary-data / asset search path at load time.
 */

    extern const jam::Identifier viewLayout;                ///< Virgin settings, seeded to eve/display.md.
    extern const jam::Identifier settingsLayout;            ///< Settings dialog layout.
    extern const jam::Identifier parametersLayout;          ///< Parameter descriptor tables.
    extern const jam::Identifier profileReport;             ///< Profile report, written on quit by a profile build.
    extern const jam::Identifier markdownSettingsDirectory; ///< User settings directory, relative to home.
    extern const jam::Identifier markdownSettingsFileName;  ///< User settings file name on disk.
    extern const jam::Identifier standaloneSettingsFileName;///< Standalone plugin state file name on disk.
    extern const jam::Identifier upNormal;                  ///< Up-button normal icon.
    extern const jam::Identifier upOver;                    ///< Up-button over icon.
    extern const jam::Identifier upDown;                    ///< Up-button down icon.
    extern const jam::Identifier downNormal;                ///< Down-button normal icon.
    extern const jam::Identifier downOver;                  ///< Down-button over icon.
    extern const jam::Identifier downDown;                  ///< Down-button down icon.
    extern const jam::Identifier shellIntegrationDirectory; ///< Shell hook folder, relative to the settings folder.
    extern const jam::Identifier zshEnvironment;            ///< zsh .zshenv that loads the EVE hooks.
    extern const jam::Identifier zshIntegration;            ///< zsh EVE hooks.
    extern const jam::Identifier bashIntegration;           ///< bash EVE hooks.
    extern const jam::Identifier powershellIntegration;     ///< PowerShell EVE hooks.
    extern const jam::Identifier shellCommand;              ///< Command that scripts run to reach EVE.
    extern const jam::Identifier cygwinPtyStamp;            ///< Hash stamp of the pty helper archive last unpacked.
    extern const jam::Identifier archiveExtension;          ///< Extension of the pty helper archive in the binary data.

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files

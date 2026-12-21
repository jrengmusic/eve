#pragma once

#if JAM_PLUGIN_BUILD_STANDALONE
#include "generated/Generated.h"

/** @brief Runs EVE as a desktop application. It owns the processor, the window and the settings file that keeps the plugin state between runs. */
class EVEStandaloneApp : public jam::Application
{
public:
    /** @brief Constructs the application with no processor and no window. initialise() creates both. */
    EVEStandaloneApp() = default;

    /** @brief Returns the project name, which also titles the window. */
    const jam::String getApplicationName() override;
    /** @brief Returns the version string of the project. */
    const jam::String getApplicationVersion() override;
    /**
     * @brief Creates the processor, restores its saved state, prepares it, then opens the window.
     *
     * @param commandLineParameters Not used.
     */
    void initialise (const jam::String& commandLineParameters) override;
    /** @brief Destroys the window before the processor, because the editor in the window refers to the processor. */
    void shutdown() override;
    /** @brief Saves the plugin state to the settings file, then quits. */
    void systemRequestedQuit() override;

private:
    /** @brief Desktop window that holds the editor. The editor is also the constrainer of the window. */
    class MainWindow : public jam::Window
    {
    public:
        /**
         * @brief Takes the editor as the content, sets the editor as the constrainer, and shows the window.
         *
         * @param editor Editor of the plugin. The window owns it. It must be a `jam::ComponentBoundsConstrainer`.
         * @param name Title of the window.
         */
        MainWindow (std::unique_ptr<jam::AudioProcessorEditor> editor, std::string_view name);
        /** @brief Clears the constrainer before the window destroys the editor that serves as the constrainer. */
        ~MainWindow() override;

        /** @brief Passes the keyboard focus to the editor. */
        void focusGained (FocusChangeType) override;
        /** @brief Tells the editor that a user resize starts. */
        void resizeStart() override;
        /** @brief Tells the editor that the user resize ends. */
        void resizeEnd() override;

    private:
        JAM_DECLARE_NON_COPYABLE (MainWindow)
    };

#if JAM_USING_PROFILER
    /** @brief Profiler of a profile build. shutdown() writes its samples to the manifest file. */
    jam::SharedInstance<jam::Profiler> profiler { std::in_place, jam::Profiler::defaultCapacity };
#endif

    /** @brief Settings file in the home directory. It holds the plugin state as Base64 text under `Id::pluginState`. */
    jam::PropertiesFile settings { jam::File::getOrCreateDirectory (jam::File::getUserHomeDirectory(), files::markdownSettingsDirectory).getChildFile (files::standaloneSettingsFileName.toString()), jam::PropertiesFile::Options {} };

    /** @brief Processor of the application. initialise() creates it, and shutdown() destroys it after the window. */
    std::unique_ptr<jam::AudioProcessor> processor;
    /** @brief Window of the application. initialise() creates it. */
    std::unique_ptr<MainWindow> mainWindow;

    JAM_DECLARE_NON_COPYABLE (EVEStandaloneApp)
};

#endif

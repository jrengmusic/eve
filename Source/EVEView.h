#pragma once
#include "generated/Generated.h"
#include "EVETerminalProcessor.h"
#include "EVEProcessor.h"

/**
 * @class EVEView
 * @brief Plugin editor of EVE: the terminal view, the markdown components and the finder.
 *
 * The view is built from the markdown view layout.
 * The view shows the `jam::TextEditor` of the terminal, and it binds the editor to the terminal processor.
 * The view runs the commands that the shell writes through the command FIFO of the terminal processor.
 * A markdown component shows the documents of a markdown file over the terminal. The `markdownFile` property of the terminal tree
 * names the file. `documentLoader` reads and parses it on a worker thread, and the component appears when the documents are ready, so
 * a long file does not stop the terminal. The component is removed when the property is empty.
 * A finder shows the files of a directory in a popup, with a search bar. It is added when the `finderDirectory` property of the terminal tree names a directory, and it is removed when that property is empty.
 *
 * @par Thread contract
 * **MESSAGE THREAD** — all methods.
 */
class EVEView
    : public jam::PluginEditor
    , public jam::ComponentBoundsConstrainer
    , public jam::FileDragAndDropTarget
    , public jam::CommandTarget
    , private jam::KeyListener
    , private jam::Timer
{
public:
    /**
     * @brief Initialises the editor with the settings of the layout, makes the editor the constrainer of its own size, and sets the scaling.
     *
     * @param newModel                 Model that holds the state of the editor.
     * @param newLayout                Layout documents of the editor.
     * @param processorToConnectTo     Processor that owns the editor. It must be an `EVEProcessor`.
     */
    EVEView (jam::AudioModel& newModel,
             jam::PluginEditorLayout& newLayout,
             jam::AudioProcessor& processorToConnectTo);

    /** @brief Stops the key listener of the root before the members are destroyed. */
    ~EVEView() override;

    /**
     * @brief Lays out the view.
     *
     * A frame change from outside the window runs no `resizeStart()`. The call closes the winsize gate, and it restarts the coalesce timer when the timer runs or the gate is open.
     */
    void resized() override;

    /** @brief Runs the base class, then writes the background colour of the window to the `background` row of the terminal tree. */
    void styleSheetChanged() override;

    /** @brief Applies the appearance of the model to the view and to the ephemeral styles, then runs the base class. */
    void setAppearance() override;

    /**
     * @brief Reloads the settings through the base class, then registers the commands again.
     * @param file   File that changed.
     * @param event  Type of change.
     */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;

    /**
     * @brief Returns the first command target among the parent components of this view.
     * @return The parent command target, or nullptr when no parent is a command target.
     */
    jam::CommandTarget* getNextCommandTarget() override;

    /**
     * @brief Runs the registry callback whose key is the name of the command.
     * @param info  Invocation that carries the command id.
     * @return True when a registry callback exists for the name of the command.
     */
    bool perform (const InvocationInfo& info) override;

private:
    /**
     * @brief Grabs the keyboard focus when the view is showing and the `focus` row of the terminal tree is true.
     *
     * The component hierarchy calls this function when the window that holds the editor is shown. A new editor takes the focus that the `focus` row already holds. The row does not change.
     *
     * The call also runs before the view is showing. A component that is not showing cannot take the keyboard focus, so the call tests `isShowing()` first.
     * The call writes nothing to the model. It does nothing when the `focus` row is false.
     */
    void parentHierarchyChanged() override;

    using jam::PluginEditor::keyPressed;

    /**
     * @brief Passes a key to the command manager, together with the markdown state.
     *
     * @param key                   Key that the user pressed.
     * @param originatingComponent  Component that originally received the key event.
     * @return                      `true` when the command manager invoked a command for the key, or when the markdown state has a `mode` property.
     */
    bool keyPressed (const jam::KeyPress& key, jam::Component* originatingComponent) override;

    /**
     * @brief Accepts a file drag unless a path holds a control byte, because the shell quote does not escape a control byte.
     * @param files  The absolute paths of the drag.
     * @return       `true` when every path has no control byte.
     */
    bool isInterestedInFileDrag (const jam::Strings& files) override;

    /**
     * @brief Returns each text editor to terminal mode, and pastes the quoted paths as one text.
     *
     * The pasted text holds no carriage return.
     *
     * @param files  The dropped paths.
     * @param x      Not used.
     * @param y      Not used.
     */
    void filesDropped (const jam::Strings& files, int x, int y) override;

    /**
     * @brief Runs as the constrainer of this editor when a user resize starts. It marks the text editors as resizing, so that they keep the winsize unchanged until the resize ends.
     *
     * It stops the coalesce timer, because the live resize now owns the gate.
     */
    void resizeStart() override;

    /**
     * @brief Ends the resize. It clears the resizing mark of the text editors.
     *
     * It applies the size rule of the processor to the terminal tree. The rule runs in place of the callback when the host
     * registers one. Under END, the host registers an empty rule for the size, so the host alone writes the size. Without a
     * registered rule, the callback writes the width and the height of the view to the `width` and `height` rows of the terminal tree.
     * It stops the coalesce timer. The timer also runs this call as the final stop of a frame change from outside the window.
     */
    void resizeEnd() override;

    /**
     * @brief Writes `Id::isResizing` to the component property of each text editor in the view.
     * @param newIsResizing  `true` holds the winsize unchanged.
     */
    void setResizing (bool newIsResizing);

    /**
     * @brief Answers whether any text editor holds the winsize gate closed. It reads the `Id::isResizing` property of the value tree of each text editor, and creates nothing.
     *
     * An absent `Id::isResizing` property reads as `false`.
     *
     * @return `true` when the `Id::isResizing` property of any text editor is true.
     */
    bool isResizing() const;

    /**
     * @brief Ends a coalesced frame change by running `resizeEnd()`.
     */
    void timerCallback() override;

    /**
     * @brief Reacts to a change of a property in the model tree.
     *
     * A change of a property of the `terminal` tree runs the handler of `terminalEvents` for that property, when a handler exists.
     * The handlers are the entries that registerTerminalEvents() adds.
     * A change of a property of the `finder` tree runs the handler of `finderEvents` for that property, when a handler exists.
     * A change of `Id::activeGridStart` on the `gridStarts` tree while an editor is in `open` mode resets `Id::page`, scrolls to the active list, and repaints the editor.
     *
     * The base class gets every change.
     *
     * @param tree      Tree that changed.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /**
     * @brief Loads the styles from the resources and the settings, then sets the appearance of the model on the default style.
     * @param settings  Settings that override the resources.
     */
    void initialiseTheme (const jam::Properties& settings) override;

    /** @brief Builds the registry with the buttons, the view components, and the callbacks. */
    void initialiseRegistry() override;

    /**
     * @brief Builds the view from the markdown view layout and the getters and events of the terminal processor, adds the view, and registers EVE's `open` mode.
     *
     * The bounds come from jam::ViewEditor::getViewBounds, applied to the `width` and `height` rows of the terminal tree and the `zoom` row.
     * resized() uses the same function. The view is built with that explicit size.
     */
    void initialiseView() override;

    /**
     * @brief Makes the editor resizable, then sets its first size from the width and height rows of the terminal tree.
     *
     * The window is made resizable without the bottom-right corner resizer. The function writes no row.
     */
    void setScaling() override;

    /**
     * @brief Registers the commands of the view with the command manager, and sets the key presses from the keys sheet.
     *
     * A view default key is added only when the config holds no key of the same type. Then every config key is appended to the keys sheet.
     * The call registers the commands of each child of the view, then of the view itself, sets the key presses,
     * and makes the view want keyboard focus.
     * It runs after initialise() in the constructor, and again after each settings file change in fileChanged().
     */
    void addCommands();

    /**
     * @brief Writes the zoom row of the terminal tree, limited with jam::Utilities::clip to the zoom range of this view.
     * @param newZoom  Zoom value to write.
     */
    void setZoom (float newZoom);

    /**
     * @brief Adds the id of every command of the `map::CommandId` map.
     * @return The ids of the commands.
     */
    jam::Array<jam::CommandID> getAllCommands() const override;

    /**
     * @brief Describes a command by the name of its `map::CommandId` entry.
     * @param commandID  Command to describe.
     * @return The info of the command.
     */
    jam::CommandInfo getCommandInfo (jam::CommandID commandID) const override;

    /**
     * @brief Registers the buttons, and the configuration of the selector that uses the buttons.
     * @param registration  Registration that receives the buttons.
     */
    void registerButtons (jam::Registry::Registration& registration);

    /**
     * @brief Registers the view components, their configurations, their events, their styles and the content of the settings.
     *
     * The event of the text editor binds the terminal input of the editor to the callback of the chain events (`TextEditor::bindToEvents()`).
     *
     * @param registration  Registration that receives the view components.
     */
    void registerViewComponents (jam::Registry::Registration& registration);

    /**
     * @brief Returns the view that owns a root component, because a registry callback receives only the root.
     * @param component  Root of the editor. The cast is not checked.
     * @return The view.
     */
    static EVEView& getEVEView (jam::Component& component);

    /**
     * @brief Adds the registry callbacks of the UI scale, the commands, the message, and the history capacity.
     *
     * The UI scale callback runs resized(). The open file command runs openFile().
     * The markdown command writes the path of the URL to the `markdownFile` row of the terminal tree.
     * The dismiss command writes an empty `markdownFile` row.
     * The zoomIn command adds the `zoomStep` of the display sheet to the zoom row, and the zoomOut command subtracts it, both through setZoom().
     * The zoomReset command sets the zoom row to 1.0 through setZoom().
     * The message callback shows the message of the message component state when its text is not empty.
     * The history capacity callback shows the history-cleared message box and runs clearHistory().
     * The `open`, `listDown`, and `listUp` callbacks enter `open` mode and step `Id::activeGridStart` through the `gridStarts` tree.
     */
    void registerCallbacks();

    /** @brief Clears the history of the terminal processor. */
    void clearHistory();

    /**
     * @brief Returns the open command that the `openWith` sheet gives for a file.
     *
     * The key is `directory` for a folder. For a file, the key is the extension, or the file name when the file has no extension.
     * The `any` entry is the fallback when the sheet has no entry for the key.
     *
     * @param file  File to open.
     * @return      Command text of the entry. The string is empty when the sheet has no entry.
     */
    jam::String getOpenCommand (const jam::File& file) const;

    /**
     * @brief Opens the url of the terminal. A local file goes to `openFile (file, terminal)`. Any other url opens in the default browser.
     */
    void openFile();

    /**
     * @brief Opens a file of the terminal.
     *
     * A missing file shows a message. An existing file runs its command when the command is a registered command.
     * Otherwise the file starts as a process when the open command is empty, when the terminal records or uses the alternate screen, or when the path holds a control byte.
     * Otherwise the text editor returns to terminal mode, so that the program gets the keys, and the shell receives the open command with the path.
     *
     * @param file      File to open.
     * @param terminal  The `terminal` tree. It gives the recording and alternate screen state.
     */
    void openFile (const jam::File& file, const jam::Properties& terminal);

    /**
     * @brief Returns the `Id::url` row of the terminal state as a jam::URL.
     *
     * Callers test isLocalFile() before getLocalFile(), because getLocalFile() asserts on a url that is not a local file.
     *
     * @return The url of the terminal.
     */
    jam::URL getUrl() const;

    /**
     * @brief Shows the documents of a markdown file in a read-only text editor over the terminal.
     *
     * `documentLoader` calls this on the message thread when a load ends. The user can open another file, or close the panel, while
     * the load runs. The call therefore ignores a job whose file is not the file of the `markdownFile` row.
     *
     * The new component replaces the ephemeral components, takes the front, and takes the keyboard focus only when the view holds it.
     * The `mode` property of the markdown state becomes panel, so that the panel keys apply.
     *
     * A job without documents clears the `markdownFile` row and shows a message: the error of the markdown validator, or the text
     * that says that the file cannot open.
     *
     * @param job  The finished load. The call moves the documents out of it.
     */
    void addMarkdown (jam::DocumentLoader::Job& job);

    /** @brief Removes the ephemeral components, then their styles. A component uses its style until it is destroyed, so this order is necessary. */
    void clearEphemerals();

    /**
     * @brief Builds the finder of a directory as an ephemeral component, then shows it when the index holds the directory.
     * @param directory  Directory that the finder browses. The call writes it to the `directory` property of the `finder` tree.
     */
    void addFinder (const jam::File& directory);

    /**
     * @brief Shows the finder in a popup menu at the prompt row, sized to the space above or below the caret.
     *
     * A menu that is higher than the display shows scroll arrows, and the finder has its own scroll. The size therefore
     * subtracts jam::PopupMenuWindow::displayEdgeMargin and the borders, as the menu does.
     *
     * The finder takes the keyboard focus after the menu is on the screen, so that the user can type with no click. A component
     * that is not on the screen cannot take it.
     *
     * A click outside the menu ends the menu, not the finder. The end of the menu therefore calls dismissFinder(), unless
     * the finder no longer exists, because then its request has already ended.
     *
     * @param finder  Finder that the menu holds. It also sets the height of the menu.
     *
     * @see setFinderMenu, dismissFinder
     */
    void showMenu (jam::FinderComponent& finder);

    /** @brief Shows each finder that is not on the screen, once the index holds its directory. The index walk is asynchronous. */
    void setFinderMenu();

    /**
     * @brief Writes a finder request to the `finder` tree of the terminal Model, then sets the `finderDirectory` row of the terminal tree.
     *
     * The view shows one finder or one markdown panel at a time. The call therefore ends an open finder first, so that its
     * client gets a reply, and closes the markdown panel.
     *
     * Each key of the `FinderRequest` table takes its value from @p arguments, or is removed when @p arguments has no value for it.
     * `Id::sink` takes @p sink. The directory is the value of the `dir` key, or the cwd of the terminal.
     *
     * @param arguments  The `key=value;…` text of the request; empty for a ctrl+f request.
     * @param sink       The sink of the request: empty for a protocol request, `open` for a ctrl+f request.
     */
    void setFinderRequest (std::string_view arguments, std::string_view sink);

    /**
     * @brief Ends the open finder request, whatever closed the finder.
     *
     * A client that asked for a finder waits for the reply. The call sends one reply for each request: the `finderDirectory`
     * row is not empty only while a request is open, and invokeSink() clears it. A finder that still runs gets the interrupt
     * status first. Without an open request, the call does nothing.
     */
    void dismissFinder();

    /**
     * @brief Gives the result of a finder request to the part that asked for it, and closes the request.
     *
     * An accepted query is appended to the history file of the `history` key, when the key is set.
     * The index can have another root than the requested directory, because the user can browse to a parent folder. The call then
     * writes the selected paths again, relative to the requested directory, because that is the directory that the client knows.
     * A request with no sink gets its reply on the pty through setFinderReport(). A request with a sink runs that sink when the status is OK.
     * Then clears the `finderDirectory` row of the terminal tree. Asserts that a sink that is not empty is in `sinks`.
     *
     * @param finder  The `finder` tree of the terminal Model.
     */
    void invokeSink (jam::Properties finder);

    /**
     * @brief Runs the callback on each text editor of the view.
     *
     * The call finds each child by its `type` property.
     *
     * @tparam Callback  Callable that takes a `jam::TextEditor&`.
     * @param callback   Runs once for each text editor.
     */
    template <typename Callback>
    void applyToTextEditors (Callback&& callback) const
    {
        applyToChildren<jam::TextEditor> (Id::textEditor, std::forward<Callback> (callback));
    }

    /**
     * @brief Runs the callback on the view and on each of its descendants whose `type` property holds the text of @p type.
     *
     * The walk is depth-first, and it visits the view before its children.
     * The cast to `ChildType` is not checked. The caller names the type that the `type` property denotes.
     *
     * @tparam ChildType  Component type of the matching children.
     * @tparam Callback   Callable that takes a `ChildType&`.
     * @param type        Value of the `type` property to match.
     * @param callback    Runs once for each matching component.
     */
    template <typename ChildType, typename Callback>
    void applyToChildren (const jam::Identifier& type, Callback&& callback) const
    {
        view->applyFunctionRecursively ([&type, &callback] (jam::Component* child)
        {
            if (jam::PropertyConvert::toString (child->getPropertyValue (Id::type)).compare (jam::Strings::getView (type)) == 0)
                callback (*static_cast<ChildType*> (child));
        });
    }

    /**
     * @brief Returns the processor that owns the editor, cast to `EVEProcessor`.
     *
     * The cast is static. The constructor requires that the owner processor is an `EVEProcessor`.
     *
     * @return The `EVEProcessor` of the editor.
     */
    EVEProcessor& getEVEProcessor() const;

    /**
     * @brief Returns the `terminal` child of the model state.
     *
     * The result is a reference to that tree, not a copy. A write through the result changes the model.
     * The result is invalid when the model state has no `terminal` child.
     *
     * @return The `terminal` tree of the model.
     */
    jam::Properties getTerminalState() const;

    /** @brief Returns the component state of the markdown component. Its `mode` property exists only while a markdown component is open. */
    jam::Properties getOrCreateMarkdownState() const;
    /** @brief Returns the `finder` child of the terminal Model. It holds the request and the result of the finder. */
    jam::Properties getOrCreateFinderState() const;

    /**
     * @brief Returns the terminal processor of the owner EVEProcessor.
     * @return The terminal processor.
     */
    EVETerminalProcessor& getTerminalProcessor() const;

    /**
     * @brief Invokes the command of the command manager with a name on each text editor of the view.
     *
     * Does nothing when the command manager has no command with that name.
     *
     * @param name  Name of the command.
     */
    void invokeCommand (const jam::Identifier& name);

    /**
     * @brief Adds the handlers of the `terminal` tree properties to `terminalEvents`.
     *
     * The `numCommands` handler runs the commands of the command FIFO through invokeCommand().
     * The `numGridEvents` and `firstLine` handlers run setGridEvents() of the terminal processor.
     * The `clipboard` handler copies the image record that the property names to the system clipboard.
     * The `shellExited` handler shows the `Id::failShellExited` message when the property is true, then invokes the quit command of the command manager.
     * The `zoom` handler sets the zoom of the view and lays it out again.
     * The `width` handler sets the width of the view and keeps its height.
     * The `height` handler sets the height of the view and keeps its width.
     * The `markdownFile` handler starts the load of the file through `documentLoader` when the property is not empty. The current view stays
     * until addMarkdown() shows the result. An empty property clears the ephemeral components and their styles, removes the `mode` property of
     * the markdown state, and gives the focus back to the root when the view held it.
     * When `JAM_USING_PROFILER` is set, the `numPrompts` handler repaints the view when the count is 1, and it sets the `Id::promptPainted` callback of the processor.
     */
    void registerTerminalEvents();

    /**
     * @brief Adds the handlers of the `finder` tree properties to `finderEvents`.
     *
     * The `status` handler dismisses all active menus when the status is set and is not `jam::FinderComponent::runningStatus`.
     * The `numFinderSnapshots` handler runs setFinderMenu().
     */
    void registerFinderEvents();

    /** @brief Registers EVE's `open` mode and status bar colour on each `jam::TextEditor` of the view. */
    void registerOpenMode();

    /** @brief Returns the `gridStarts` child tree of the terminal state. */
    jam::Properties getGridStarts() const;

#if JAM_USING_PROFILER
    /** @brief Zone that measures the destruction of the editor. The destructor opens it. */
    std::optional<jam::Profiler::Zone> editorDelete;
#endif

    /** Shared instance of the `map::CommandId` map. */
    jam::SharedInstance<map::CommandId> commandId { std::in_place };
    /** Shared instance of the `map::MatrixCommandId` map, the commands of the finder panes. */
    jam::SharedInstance<map::MatrixCommandId> matrixCommandId { std::in_place };
    /** Shared instance of the `map::FinderCommandId` map. */
    jam::SharedInstance<map::FinderCommandId> finderCommandId { std::in_place };
    /** Shared instance of the `map::FinderRequest` map, the keys of a finder request. */
    jam::SharedInstance<map::FinderRequest> finderRequest { std::in_place };

    /** Command manager of the view. It registers the commands of the view and matches the key presses against the key sheet from addCommands(). */
    jam::SharedInstance<jam::CommandManager> commandManager { std::in_place };
    /** Shared instance of the `map::EditorMode` map. */
    jam::SharedInstance<map::EditorMode> editorMode { std::in_place };

    /** Overlay that shows the settings message. It shows the message when the message callback runs with a non-empty MESSAGE component property. */
    jam::MessageOverlay messageOverlay;

    /** @brief Handlers of the `terminal` tree, keyed by property. registerTerminalEvents() adds them. */
    jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (const jam::Properties&)> terminalEvents;
    /** @brief Handlers of the `finder` tree, keyed by property. registerFinderEvents() adds them. */
    jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (const jam::Properties&)> finderEvents;
    /** @brief Receivers of an accepted finder selection, keyed by the sink name of the request. */
    jam::Function::Map<std::string_view, jam::Function::pointerCapacity, void (const jam::Properties&)> sinks;
    /** @brief Directory index of the finder. It outlives each finder popup, so a second popup reuses the walk. */
    jam::FinderIndex finderIndex { getTerminalProcessor().getModel(), Id::cacheName, ProjectInfo::versionString };

    /** @brief Styles of the ephemeral components. Each style is owned here and cleared with the components. */
    jam::Owner<jam::StyleSheet> ephemeralStyles;

    /** @brief Ephemeral components of the view, such as the markdown components. Each is owned here. */
    jam::Owner<jam::Component> ephemerals;

    /** @brief Reads and parses the file of the `markdownFile` row off the message thread. It is the last member, so its destructor stops the load before the components and the styles are destroyed. */
    jam::DocumentLoader documentLoader { [this] (jam::DocumentLoader::Job& job) { addMarkdown (job); } };

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (EVEView)
};

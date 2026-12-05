#include "EVEView.h"
#include "ShellIntegration.h"

static std::optional<int> getActiveGridLine (const jam::TextEditor& editor, const juce::ValueTree& lists)
{
    const auto gridStart { static_cast<juce::int64> (lists.getProperty (Id::activeGridStart)) };

    if (lists.getNumChildren() > 0 and editor.hasGridLine (gridStart))
        return editor.getGridLine (gridStart);

    return std::nullopt;
}

static juce::juce_wchar getLinkLabel (const juce::String& name, const jam::HashSet<juce::juce_wchar>& used)
{
    static constexpr const char* const allLetters { "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ" };

    const auto source { name + juce::String { allLetters } };

    for (auto character { source.getCharPointer() }; not character.isEmpty(); ++character)
        if (juce::CharacterFunctions::isLetter (*character) and *character <= Chars::lowerZ and not used.contains (*character)) return *character;

    return Chars::nullCharacter;
}

static int getLinkLabelColumn (const jam::AttributedString& cells, juce::Range<int> run, const juce::String& name, juce::juce_wchar label)
{
    const auto nameStart { juce::jmax (run.getStart(), run.getEnd() - name.length()) };

    for (int column { nameStart }; column < run.getEnd(); ++column)
        if (cells.getCodepoint (column) == static_cast<char32_t> (label)) return column;

    return run.getStart();
}

template <typename Callback>
static bool applyToLinkLabels (const jam::TextEditor& editor, const juce::ValueTree& lists, Callback&& callback)
{
    const auto page { static_cast<int> (editor.getValueTree().getProperty (Id::page)) };
    int linkPage { 0 };
    jam::HashSet<juce::juce_wchar> used;

    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
    {
        const auto& cells { editor.getCells (*line) };
        const auto& links { cells.getLinks() };

        for (const auto& [run, ordinal] : cells.getLinkRuns())
        {
            const auto& link { links.at (ordinal) };
            const auto fileName { juce::URL { link.uri }.getFileName() };
            const auto name { fileName.isNotEmpty() ? fileName : link.uri };
            auto label { getLinkLabel (name, used) };

            if (label == Chars::nullCharacter and not used.empty())
            {
                ++linkPage;
                used.clear();
                label = getLinkLabel (name, used);
            }

            if (label != Chars::nullCharacter)
                used.insert (label);

            if (label != Chars::nullCharacter and linkPage == page and callback (juce::Point<int> { getLinkLabelColumn (cells, run, name, label), *line }, label)) return true;
        }
    }

    return false;
}

static void setViewToList (jam::TextEditor& editor, const juce::ValueTree& lists)
{
    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
        editor.setViewToBounds (editor.getCellBounds (*line, 0));
}

static void setActiveGridStart (juce::ValueTree lists, int direction)
{
    const auto target { lists.getChild (lists.indexOf (lists.getChildWithProperty (Id::value, lists.getProperty (Id::activeGridStart))) + direction) };

    if (target.isValid())
        lists.setProperty (Id::activeGridStart, target.getProperty (Id::value), nullptr);
}

static bool setOpenKey (jam::TextEditor& editor, const juce::ValueTree& lists, const juce::KeyPress& key)
{
    const auto isModified { key.getModifiers().isCtrlDown() or key.getModifiers().isCommandDown() };
    const auto isPageKey { not isModified and key.getKeyCode() == juce::KeyPress::tabKey };
    juce::Point<int> cell;
    const auto isLabel { not isPageKey and not isModified and applyToLinkLabels (editor, lists, [&cell, character = key.getTextCharacter()] (juce::Point<int> link, juce::juce_wchar label)
    {
        cell = link;
        return label == character;
    }) };

    if (isPageKey)
    {
        auto editorState { editor.getValueTree() };
        editorState.setProperty (Id::page, static_cast<int> (editorState.getProperty (Id::page)) + 1, nullptr);

        if (not applyToLinkLabels (editor, lists, [] (juce::Point<int>, juce::juce_wchar) { return true; }))
            editorState.setProperty (Id::page, 0, nullptr);

        editor.repaint();
    }

    if (isLabel)
    {
        editor.setModeToDefault();
        editor.setLink (cell);
    }

    return isPageKey or isLabel;
}

static void paintOpenMode (juce::Graphics& g, const jam::TextEditor& editor, const juce::ValueTree& lists)
{
    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
        editor.paintLineHighlight (g, *line);

    g.setFont (juce::Font { editor.getStyle().getMonoBoldFont() });

    applyToLinkLabels (editor, lists, [&editor, &g] (juce::Point<int> cell, juce::juce_wchar label)
    {
        const auto bounds { editor.getCellBounds (cell.y, cell.x) };

        g.setColour (editor.findColour (jam::TextEditor::linkLabelBackgroundColourId));
        g.fillRect (bounds);
        g.setColour (editor.findColour (jam::TextEditor::linkLabelTextColourId));
        g.drawText (juce::String::charToString (label), bounds, juce::Justification::centred, false);

        return false;
    });
}

EVEView::EVEView (jam::AudioModel& newModel,
                  jam::PluginEditorLayout& newLayout,
                  juce::AudioProcessor& processorToConnectTo)
    : jam::PluginEditor (processorToConnectTo, newModel, newLayout)
    , messageOverlay (newModel.getOrCreateComponentState (jam::Format::toTag (Id::message)), [this] { return theme->getMonoFont(); })
{
    registerTerminalEvents();
    registerFinderEvents();
    initialise (layout.getOrCreateSettings());
    addCommands();
    addChildComponent (messageOverlay);
    setConstrainer (this);
    setScaling();

    registry->callbacks.get (jam::Format::toType (Id::message).toString(), static_cast<juce::Component&> (*this));
    getTerminalState().setProperty (Id::markdownFile, juce::String {}, nullptr);
}

EVEView::~EVEView()
{
#if JAM_USING_PROFILER
    editorDelete.emplace (Id::editorDelete);
#endif
}

void EVEView::resized()
{
    if (isTimerRunning() or not isResizing())
    {
        setResizing (true);
        startTimer (coalesceWindowTimeMs);
    }

    const auto zoom { static_cast<float> (getTerminalState().getProperty (Id::zoom)) };

    view->setBounds (jam::ViewEditor::getViewBounds (model, getLocalBounds(), zoom));
    view->setTransform (juce::AffineTransform::scale (zoom));
    messageOverlay.setBounds (getLocalBounds());

    for (const auto& ephemeral : ephemerals)
        ephemeral->setBounds (getLocalBounds());
}

void EVEView::lookAndFeelChanged()
{
    jam::PluginEditor::lookAndFeelChanged();
    getTerminalState().setProperty (Id::background, juce::var { static_cast<juce::int64> (findColour (juce::ResizableWindow::backgroundColourId).getARGB()) }, nullptr);
}

void EVEView::setAppearance()
{
    jam::ViewManager::setAppearance (view.get(), ephemeralStyles, model.getAppearance());
    jam::PluginEditor::setAppearance();
}

bool EVEView::isInterestedInFileDrag (const juce::StringArray& files)
{
    return std::none_of (files.begin(), files.end(), [] (const juce::String& file) { return ShellIntegration::hasControlByte (file.toRawUTF8()); });
}

void EVEView::filesDropped (const juce::StringArray& files, int, int)
{
    const auto text { getTerminalProcessor().getQuotedPaths (files) };

    applyToTextEditors ([&text] (jam::TextEditor& editor)
    {
        editor.setMode (map::EditorMode::terminal);
        editor.setPaste (text);
    });
}

void EVEView::focusGained (FocusChangeType)
{
    if (auto traverser { createKeyboardFocusTraverser() })
    {
        if (auto* defaultComponent { traverser->getDefaultComponent (this) })
            defaultComponent->grabKeyboardFocus();
    }
}

void EVEView::parentHierarchyChanged()
{
    if (isShowing() and static_cast<bool> (getTerminalState().getProperty (Id::focus)))
        grabKeyboardFocus();
}

bool EVEView::keyPressed (const juce::KeyPress& key)
{
    auto markdownState { getOrCreateMarkdownState() };

    return commandManager->invokeKey (key, markdownState, false) or markdownState.hasProperty (Id::mode);
}

void EVEView::resizeStart()
{
    stopTimer();
    setResizing (true);
}

void EVEView::resizeEnd()
{
    stopTimer();
    setResizing (false);

    auto terminal { getTerminalState() };

    getEVEProcessor().applyRule (Id::size, [this] (juce::ValueTree& tree)
    {
        tree.setProperty (Id::width, getWidth(), nullptr);
        tree.setProperty (Id::height, getHeight(), nullptr);
    }, terminal);
}

void EVEView::setResizing (bool newIsResizing)
{
    applyToTextEditors ([this, newIsResizing] (jam::TextEditor& editor)
    {
        model.getOrCreateComponentProperty (editor.getComponentID(), Id::isResizing).setValue (newIsResizing);
    });
}

bool EVEView::isResizing() const
{
    bool isAnyResizing { false };

    applyToTextEditors ([&isAnyResizing] (jam::TextEditor& editor)
    {
        isAnyResizing = isAnyResizing or static_cast<bool> (editor.getValueTree().getProperty (Id::isResizing));
    });

    return isAnyResizing;
}

void EVEView::timerCallback() { resizeEnd(); }

void EVEView::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree.hasType (jam::Format::toType (Id::terminal)) and terminalEvents.contains (property))
        terminalEvents.get (property, tree);

    if (tree.hasType (jam::Format::toType (Id::finder)) and finderEvents.contains (property))
        finderEvents.get (property, tree);

    if (tree.hasType (jam::Format::toType (Id::gridStarts)) and property == Id::activeGridStart)
    {
        applyToTextEditors ([&tree] (jam::TextEditor& editor)
        {
            if (editor.getMode() == map::EditorMode::open)
            {
                editor.getValueTree().setProperty (Id::page, 0, nullptr);
                setViewToList (editor, tree);
                editor.repaint();
            }
        });
    }

    jam::PluginEditor::valueTreePropertyChanged (tree, property);
}

void EVEView::registerTerminalEvents()
{
    terminalEvents.add (Id::numCommands, [this] (const juce::Identifier&, const juce::ValueTree&)
    {
        getTerminalProcessor().applyCommands ([this] (const juce::Identifier& name) { invokeCommand (name); });
    });

    terminalEvents.add (Id::numFinderRequests, [this] (const juce::Identifier&, const juce::ValueTree&)
    {
        getTerminalProcessor().applyFinderRequests ([this] (std::string_view request) { setFinderRequest (request, {}); });
    });

    for (const auto& id : { Id::numGridEvents, Id::firstLine })
        terminalEvents.add (id, [this] (const juce::Identifier&, const juce::ValueTree&) { getTerminalProcessor().setGridEvents(); });

    terminalEvents.add (Id::clipboard, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        getTerminalProcessor().copyToClipboard (static_cast<juce::int64> (terminal.getProperty (Id::clipboard)));
    });

    terminalEvents.add (Id::shellExited, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<bool> (terminal.getProperty (Id::shellExited)))
        {
            messageOverlay.showMessage (Id::failShellExited);
            commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
        }
    });

    terminalEvents.add (Id::shellNotFound, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        const auto program { terminal.getProperty (Id::shellNotFound).toString() };

        if (program.isNotEmpty())
            messageOverlay.showMessage (Id::failShellNotFound + program);
    });

    terminalEvents.add (Id::zoom, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        setZoom (static_cast<float> (terminal.getProperty (Id::zoom)));
        resized();
    });

    terminalEvents.add (Id::width, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        setSize (static_cast<int> (terminal.getProperty (Id::width)), getHeight());
    });

    terminalEvents.add (Id::height, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        setSize (getWidth(), static_cast<int> (terminal.getProperty (Id::height)));
    });

    terminalEvents.add (Id::markdownFile, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        const auto path { terminal.getProperty (Id::markdownFile).toString() };
        const auto hadFocus { hasKeyboardFocus (true) };

        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addMarkdown (juce::File { path }, hadFocus);
        }
        else
        {
            getOrCreateMarkdownState().removeProperty (Id::mode, nullptr);

            if (hadFocus)
                grabKeyboardFocus();
        }
    });

    terminalEvents.add (Id::focus, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<bool> (terminal.getProperty (Id::focus)))
        {
            if (isShowing())
                grabKeyboardFocus();
        }
        else if (terminal.getProperty (Id::finderDirectory).toString().isNotEmpty())
        {
            jam::dismissAllActiveMenus();
        }
    });

    terminalEvents.add (Id::finderDirectory, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        const auto path { terminal.getProperty (Id::finderDirectory).toString() };
        jam::dismissAllActiveMenus();
        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addFinder (juce::File { path });
        }
        else
        {
            if (isShowing() and static_cast<bool> (terminal.getProperty (Id::focus)))
                grabKeyboardFocus();
        }
    });

    sinks.add (std::string_view { Id::open.getCharPointer().getAddress() }, [this] (const std::string_view&, const juce::ValueTree& finder)
    {
        if (static_cast<int> (finder.getProperty (Id::mode)) == static_cast<int> (map::EditorMode::fuzzy))
        {
            auto paths (juce::StringArray::fromLines (finder.getProperty (Id::selection).toString()));
            paths.removeEmptyStrings();

            if (isInterestedInFileDrag (paths))
                filesDropped (paths, 0, 0);
        }
        else
        {
            const auto file { finderIndex.getFile (jam::DirectoryDocument::rootLine).getChildFile (jam::Strings::fromLines (finder.getProperty (Id::selection).toString()).at (0)) };

            getTerminalState().setProperty (Id::url, juce::URL { file }.toString (false), nullptr);
            getTerminalState().setProperty (Id::finderDirectory, juce::String {}, nullptr);
            openFile();
        }
    });

#if JAM_USING_PROFILER
    terminalEvents.add (Id::numPrompts, [this] (const juce::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<int> (terminal.getProperty (Id::numPrompts)) == 1)
        {
            repaint();

            if (auto* peer { getPeer() })
                peer->performAnyPendingRepaintsNow();

            getEVEProcessor().applyRule (Id::promptPainted, [this] { commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true); });
        }
    });
#endif
}

void EVEView::registerFinderEvents()
{
    finderEvents.add (Id::status, [] (const juce::Identifier&, const juce::ValueTree& finder)
    {
        if (finder.hasProperty (Id::status) and static_cast<int> (finder.getProperty (Id::status)) != jam::FinderComponent::runningStatus)
            jam::dismissAllActiveMenus();
    });

    finderEvents.add (Id::numFinderSnapshots, [this] (const juce::Identifier&, const juce::ValueTree&)
    {
        setFinderMenu();
    });
}

void EVEView::initialiseTheme (const juce::ValueTree& settings)
{
    styleManager.create (layout.fonts, settings);

    theme.create (*styleManager, model.getAppearance());
    setLookAndFeel (theme.get());
}

void EVEView::initialiseRegistry()
{
    jam::Registry::Registration registration;

    registerButtons (registration);
    registerViewComponents (registration);

    registry.create (registration);
    registerCallbacks();
}

static void setNavigationButtons (jam::Selector* s)
{
    auto* reg { jam::Registry::getInstance() };
    jassert (reg != nullptr);

    s->setNavigationButtons (jam::Registry::toButton (reg->make.get (Id::up)),
                             jam::Registry::toButton (reg->make.get (Id::down)));
}

static void addAppearanceItemList (jam::Selector* selector)
{
    selector->addItemList (map::Appearance::getInstance()->get());
}

static void addUIScaleItemList (jam::Selector* selector)
{
    selector->addItemList (map::UIScaleMap::getInstance()->get());
}

void EVEView::registerButtons (jam::Registry::Registration& registration)
{
    registration.buttons = [] (jam::Registry& r)
    {
        r.registerComponent<jam::ButtonSVG> (Id::button);
        r.registerComponent<jam::ButtonSVG> (Id::up,
                                             juce::StringArray { BinaryData::getString (files::upNormal),
                                                                 BinaryData::getString (files::upOver),
                                                                 BinaryData::getString (files::upDown),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String() });
        r.registerComponent<jam::ButtonSVG> (Id::down,
                                             juce::StringArray { BinaryData::getString (files::downNormal),
                                                                 BinaryData::getString (files::downOver),
                                                                 BinaryData::getString (files::downDown),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String(),
                                                                 juce::String() });
    };

    registration.config = [] (jam::Registry& r)
    {
        r.registerConfig<jam::Selector, &setNavigationButtons> (Id::selector);
    };
}

void EVEView::registerViewComponents (jam::Registry::Registration& registration)
{
    registration.viewComponents = [] (jam::Registry& r)
    {
        r.registerComponent<juce::Label> (Id::label);
        r.registerComponent<jam::Selector> (Id::selector);
        r.registerComponent<jam::TextEditor> (Id::textEditor);
        r.registerComponent<jam::ImagePreviewComponent> (Id::imagePreviewComponent);
        r.registerComponent<jam::TextEditor> (Id::markdown);

        r.registerConfig<jam::Selector, &addAppearanceItemList> (Id::selector, jam::Format::toTag (Id::appearance));
        r.registerConfig<jam::Selector, &addUIScaleItemList> (Id::selector, jam::Format::toTag (Id::UIScale));
    };

    registration.events = [] (jam::Registry& r)
    {
        r.bindEvent.add (
            Id::textEditor,
            [] (const juce::String&, juce::Component* component, jam::ViewManager::Events* chainEvents, const juce::String& eventName, const juce::String&)
            {
                auto* textEditor { static_cast<jam::TextEditor*> (component) };

                textEditor->bindToEvents (chainEvents->at (juce::Identifier { eventName }));
            });
    };

    registration.styles = [] (jam::Registry& r)
    {
        r.registerStyle<jam::StyleTerminal> (Id::textEditor);
        r.registerStyle<jam::StyleMarkdown> (Id::markdown);
    };

    registration.makeContent = [] (jam::Registry& r)
    {
        r.makeContent.add (
            Id::settings,
            [] (const juce::String&, jam::AudioModel& modelToUse, juce::LookAndFeel& lookAndFeel)
            {
                return jam::ViewSettings::create (modelToUse, lookAndFeel, *jam::HtmlDocument::getOrCreate (juce::Identifier { files::settingsLayout }));
            });
    };
}

void EVEView::registerCallbacks()
{
    registry->callbacks.add (jam::Format::toType (Id::UIScale),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).resized();
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::openFile),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).openFile();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::markdown),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };
                                 const auto url { editor.getUrl() };

                                 if (url.isLocalFile())
                                     editor.getTerminalState().setProperty (Id::markdownFile, url.getLocalFile().getFullPathName(), nullptr);
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::dismiss),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 if (editor.getTerminalState().getProperty (Id::markdownFile).toString().isNotEmpty())
                                     editor.getTerminalState().setProperty (Id::markdownFile, juce::String {}, nullptr);
                                 else
                                     editor.commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomIn),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 editor.setZoom (static_cast<float> (editor.getTerminalState().getProperty (Id::zoom)) + static_cast<float> (editor.styleManager->getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomOut),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 editor.setZoom (static_cast<float> (editor.getTerminalState().getProperty (Id::zoom)) - static_cast<float> (editor.styleManager->getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomReset),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).setZoom (1.0f);
                             });

    registry->callbacks.add (jam::Format::toType (Id::message),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };
                                 const auto errors { editor.model.getOrCreateComponentProperty (jam::Format::toTag (Id::message), Id::value).toString() };

                                 if (errors.isNotEmpty())
                                     editor.messageOverlay.showMessage (errors);
                             });

    registry->callbacks.add (jam::Format::toType (Id::historyCapacity),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 jam::MessageBox::historyCleared (&editor);
                                 editor.clearHistory();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::open),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).applyToTextEditors ([] (jam::TextEditor& editor) { editor.setMode (map::EditorMode::open); });
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listDown),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static constexpr int nextEntry { 1 };
                                 setActiveGridStart (static_cast<EVEView&> (c).getGridStarts(), nextEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listUp),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static constexpr int previousEntry { -1 };
                                 setActiveGridStart (static_cast<EVEView&> (c).getGridStarts(), previousEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::finder),
                             [] (const juce::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).setFinderRequest ({}, Id::open.toString());
                             });
}

void EVEView::initialiseView()
{
    auto& terminalProcessor { getTerminalProcessor() };
    const auto terminal { getTerminalState() };
    const auto zoom { static_cast<float> (terminal.getProperty (Id::zoom)) };
    const auto viewBounds { jam::ViewEditor::getViewBounds (model, { static_cast<int> (terminal.getProperty (Id::width)), static_cast<int> (terminal.getProperty (Id::height)) }, zoom) };

    view = jam::ViewEditor::create<jam::MarkdownDocument> (model, *theme, terminalProcessor.userInterfaceGetters, terminalProcessor.chainEvents, files::viewLayout, viewBounds.getWidth(), viewBounds.getHeight());
    addAndMakeVisible (view.get());
    registerOpenMode();
}

void EVEView::registerOpenMode()
{
    applyToTextEditors ([this] (jam::TextEditor& editor)
    {
        editor.setModeColour (map::EditorMode::open, jam::TextEditorStatusBar::openColourId);
        editor.registerMode (map::EditorMode::open,
                             [this] (jam::TextEditor& target, const juce::KeyPress& key)
                             {
                                 auto terminal { getTerminalState() };

                                 if (not setOpenKey (target, getGridStarts(), key))
                                     commandManager->invokeKey (key, terminal, false);

                                 return true;
                             },
                             {},
                             true,
                             false,
                             [this] (jam::TextEditor& target)
                             {
                                 target.getValueTree().setProperty (Id::page, 0, nullptr);
                                 setViewToList (target, getGridStarts());
                             },
                             [this] (juce::Graphics& g, const jam::TextEditor& target)
                             {
                                 paintOpenMode (g, target, getGridStarts());
                             });
    });
}

juce::ValueTree EVEView::getGridStarts() const
{
    return getTerminalState().getChildWithName (jam::Format::toType (Id::gridStarts));
}

juce::ValueTree EVEView::getViewDefaultKeys() const
{
    auto keys { jam::TextEditor::getDefaultKeys() };
    keys.appendChild (juce::ValueTree { Id::open, { { Id::value, "o" }, { Id::mode, "terminal" }, { Id::layer, "prefix" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::listDown, { { Id::value, "ctrl+shift+j" }, { Id::mode, "open" }, { Id::layer, "" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::listUp, { { Id::value, "ctrl+shift+k" }, { Id::mode, "open" }, { Id::layer, "" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::defaultMode, { { Id::value, "escape" }, { Id::mode, "open" }, { Id::layer, "" } } }, nullptr);
    getEVEProcessor().applyRule (Id::keys, [] (juce::ValueTree&) {}, keys);
    return keys;
}

void EVEView::getAllCommands (juce::Array<juce::CommandID>& commands)
{
    jam::CommandManager::addCommands (commands, *commandId);
    jam::CommandManager::addCommands (commands, *matrixCommandId);
    jam::CommandManager::addCommands (commands, *finderCommandId);
}

void EVEView::getCommandInfo (juce::CommandID commandID, juce::ApplicationCommandInfo& result)
{
    const auto name { commandId->get().contains (commandID) ? commandId->get (commandID)
                      : matrixCommandId->get().contains (commandID) ? matrixCommandId->get (commandID)
                                                                    : finderCommandId->get (commandID) };
    jam::CommandManager::setInfo (result, name.toString());
}

void EVEView::setScaling()
{
    const auto terminal { getTerminalState() };

    setResizable (true, false);
    setSize (static_cast<int> (terminal.getProperty (Id::width)), static_cast<int> (terminal.getProperty (Id::height)));
}

void EVEView::setZoom (float newZoom)
{
    static constexpr float minimumZoom { 0.25f };
    static constexpr float maximumZoom { 4.0f };

    getTerminalState().setProperty (Id::zoom, juce::jlimit (minimumZoom, maximumZoom, newZoom), nullptr);
}

void EVEView::addCommands()
{
    const auto keysSheet { jam::Format::toType (Id::keys) };
    const auto config { styleManager->getConfig (keysSheet) };
    juce::ValueTree keys { keysSheet };

    for (const auto& defaultKey : getViewDefaultKeys())
        if (not config.getChildWithName (jam::Format::toType (defaultKey.getType())).isValid())
            keys.appendChild (defaultKey.createCopy(), nullptr);

    for (const auto& configKey : config)
        keys.appendChild (configKey.createCopy(), nullptr);

    jam::Component::applyFunctionRecursively (view.get(), [this] (juce::Component* child)
    {
        commandManager->registerAllCommandsForTarget (dynamic_cast<juce::ApplicationCommandTarget*> (child));
    });

    commandManager->registerAllCommandsForTarget (this);
    commandManager->setKeyPresses (keys);
    setWantsKeyboardFocus (true);
}

void EVEView::fileChanged (const juce::File& file, jam::File::Watcher::Event event)
{
    jam::PluginEditor::fileChanged (file, event);
    addCommands();
}

juce::ApplicationCommandTarget* EVEView::getNextCommandTarget()
{
    return findFirstTargetParentComponent();
}

bool EVEView::perform (const InvocationInfo& info)
{
    const auto name { commandManager->getNameOfCommand (info.commandID) };
    const auto isPerformed { registry->callbacks.contains (name) };

    if (isPerformed)
        registry->callbacks.get (name, static_cast<juce::Component&> (*this));

    return isPerformed;
}

void EVEView::paintOverChildren (juce::Graphics& g) { transition.paint (g, getLocalBounds()); }

EVEProcessor& EVEView::getEVEProcessor() const
{
    return static_cast<EVEProcessor&> (*getAudioProcessor());
}

EVETerminalProcessor& EVEView::getTerminalProcessor() const
{
    return getEVEProcessor().getTerminalProcessor();
}

juce::ValueTree EVEView::getTerminalState() const
{
    return model.state.getChildWithName (jam::Format::toType (Id::terminal));
}

juce::ValueTree EVEView::getOrCreateMarkdownState() const
{
    return model.getOrCreateComponentState (jam::Format::toTag (Id::markdown));
}

void EVEView::clearHistory()
{
    getTerminalProcessor().clearHistory();
}

juce::String EVEView::getOpenCommand (const juce::File& file) const
{
    const auto table { styleManager->getConfig (jam::Format::toType (Id::openWith)) };
    const auto extension { file.getFileExtension() };
    const auto key { file.isDirectory() ? jam::Format::toType (Id::directory)
                                        : jam::Format::toType (juce::Identifier { extension.isEmpty() ? file.getFileName() : extension }) };

    return table.getProperty (key, table.getProperty (jam::Format::toType (Id::any))).toString();
}

void EVEView::openFile()
{
    const auto url { getUrl() };

    if (url.isLocalFile())
        openFile (url.getLocalFile(), getTerminalState());
    else
        url.launchInDefaultBrowser();
}

void EVEView::openFile (const juce::File& file, const juce::ValueTree& terminal)
{
    const auto path { file.getFullPathName() };
    const auto value { getOpenCommand (file) };
    const auto* command { value.isEmpty() ? nullptr : commandManager->getCommandForName (juce::Identifier { value }) };
    const auto isBusy { static_cast<bool> (terminal.getProperty (Id::isRecording)) or static_cast<bool> (terminal.getProperty (Id::alternateScreen)) };

    if (file.exists())
    {
        if (command != nullptr) commandManager->invokeDirectly (command->commandID, false);
        else if (value.isEmpty() or isBusy or ShellIntegration::hasControlByte (path.toRawUTF8())) file.startAsProcess();
        else
        {
            applyToTextEditors ([] (jam::TextEditor& editor) { editor.setMode (map::EditorMode::terminal); });
            getTerminalProcessor().setOpenCommand (value.toRawUTF8(), path.toRawUTF8());
        }
    }
    else
    {
        messageOverlay.showMessage (Id::failNoOpenFile + file.getFileName().quoted (Chars::singleQuote));
    }
}

juce::URL EVEView::getUrl() const
{
    return juce::URL { getTerminalState().getProperty (Id::url).toString() };
}

void EVEView::addMarkdown (const juce::File& file, bool shouldGrabFocus)
{
    static constexpr int firstFocusOrder { 1 };

    const juce::MemoryMappedFile source { file, juce::MemoryMappedFile::readOnly };

    if (source.getData() != nullptr)
    {
        const std::string_view text { static_cast<const char*> (source.getData()), source.getSize() };

        if (auto document { jam::MarkdownDocument::parse (text, file.getFullPathName()) }; document != nullptr)
        {
            const auto markdownType { Id::markdown.toString() };
            auto* markdown { static_cast<jam::TextEditor*> (jam::ViewManager::addComponent (ephemerals,
                                                                                                   ephemeralStyles,
                                                                                                   jam::Registry::getInstance(),
                                                                                                   markdownType,
                                                                                                   juce::String {},
                                                                                                   markdownType,
                                                                                                   juce::String {},
                                                                                                   juce::String {},
                                                                                                   model.getAppearance(),
                                                                                                   markdownType)) };

            addAndMakeVisible (markdown);
            markdown->setBounds (getLocalBounds());
            markdown->setDocument (std::move (*document));
            markdown->setWantsKeyboardFocus (true);
            markdown->setExplicitFocusOrder (firstFocusOrder);
            markdown->toFront (shouldGrabFocus);
            messageOverlay.toFront (false);
            getOrCreateMarkdownState().setProperty (Id::mode, static_cast<int> (map::EditorMode::panel), nullptr);
        }
        else
        {
            getTerminalState().setProperty (Id::markdownFile, juce::String {}, nullptr);
            messageOverlay.showMessage (jam::MarkdownDocument::isValid (text, file.getFullPathName()).getErrorMessage());
        }
    }
    else
    {
        getTerminalState().setProperty (Id::markdownFile, juce::String {}, nullptr);
        messageOverlay.showMessage (Id::failNoOpenFile + file.getFileName().quoted (Chars::singleQuote));
    }
}

void EVEView::addFinder (const juce::File& directory)
{
    auto finderState { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Format::toType (Id::finder), nullptr) };
    finderState.setProperty (Id::directory, directory.getFullPathName(), nullptr);

    auto& finderStyle { *ephemeralStyles.add (jam::ViewManager::getStyle (jam::Registry::getInstance(), Id::textEditor.toString(), model.getAppearance())) };
    auto& previewStyle { *ephemeralStyles.add (jam::ViewManager::getStyle (jam::Registry::getInstance(), Id::markdown.toString(), model.getAppearance())) };
    jam::ViewManager::addComponent (ephemerals,
                                    ephemeralStyles,
                                    jam::Registry::getInstance(),
                                    std::make_unique<jam::FinderComponent> (getTerminalProcessor().getModel(), finderIndex, finderStyle, previewStyle),
                                    Id::finder.toString(),
                                    juce::String {},
                                    juce::String {},
                                    juce::String {},
                                    juce::String {},
                                    model.getAppearance(),
                                    jam::Format::toTag (Id::finder));

    setFinderMenu();
}

void EVEView::setFinderMenu()
{
    const auto finderState { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Format::toType (Id::finder), nullptr) };
    const juce::File directory { finderState.getProperty (Id::directory).toString() };

    if (finderIndex.findLine (directory) != jam::ListDocument::absentLine)
    {
        for (const auto& ephemeral : ephemerals)
        {
            if (auto* finder { dynamic_cast<jam::FinderComponent*> (ephemeral.get()) }; finder != nullptr and not finder->isShowing())
                showMenu (*finder, directory);
        }
    }
}

void EVEView::showMenu (juce::Component& finder, const juce::File& directory)
{
    static constexpr int itemResultID { 1 };
    juce::Rectangle<int> caret;
    applyToTextEditors ([&caret] (jam::TextEditor& editor) { caret = editor.localAreaToGlobal (editor.getCaretBounds()); });
    jassert (not caret.isEmpty());
    const auto padding { styleManager->getWindowStyle<int> (Id::padding) };
    const auto menuBorder { getLookAndFeel().getPopupMenuBorderSize() };
    const auto itemWidth { getWidth() - 2 * padding - 2 * menuBorder };
    const auto& style { static_cast<const jam::StyleCustom&> (finder.getLookAndFeel()) };
    const auto screen { getScreenBounds() };
    const auto available { juce::jmax (caret.getY() - screen.getY(), screen.getBottom() - caret.getBottom()) };
    const auto height { getFinderHeight (directory, style, available) };
    const auto target { screen.reduced (padding, 0).withY (caret.getY()).withHeight (caret.getHeight()) };
    juce::PopupMenu menu;
    menu.addCustomItem (itemResultID, finder, itemWidth, height, false);
    jam::showWithOptionalCallback (menu,
                                   juce::PopupMenu::Options().withTargetComponent (this)
                                                             .withTargetScreenArea (target)
                                                             .withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::downwards),
                                   juce::ModalCallbackFunction::forComponent (+[] (int, EVEView* view)
                                   {
                                       auto finderState { view->getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Format::toType (Id::finder), nullptr) };

                                       if (static_cast<int> (finderState.getProperty (Id::status)) == jam::FinderComponent::runningStatus)
                                           finderState.setProperty (Id::status, jam::FinderComponent::interruptStatus, nullptr);

                                       view->invokeSink (finderState);
                                   }, this),
                                   false);
    finder.grabKeyboardFocus();
}

void EVEView::setFinderRequest (std::string_view arguments, const juce::String& sink)
{
    auto terminal { getTerminalState() };
    auto finder { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Format::toType (Id::finder), nullptr) };

    terminal.setProperty (Id::finderDirectory, juce::String {}, nullptr);

    for (const auto& [ordinal, id] : finderRequest->get())
    {
        if (const auto value { jam::TerminalProcessor::getArgumentValue (arguments, std::string_view { id.getCharPointer().getAddress() }) }; not value.empty())
            jam::TerminalProcessor::applyToDecodedText (value, [&finder, &id = id] (std::string_view decoded) { finder.setProperty (id, jam::Strings::fromView (decoded), nullptr); });
        else
            finder.removeProperty (id, nullptr);
    }

    finder.setProperty (Id::sink, sink, nullptr);

    const auto requestedDirectory { finder.getProperty (finderRequest->get (static_cast<int> (map::FinderRequest::directory))).toString() };

    terminal.setProperty (Id::finderDirectory, requestedDirectory.isNotEmpty() ? requestedDirectory : juce::URL { terminal.getProperty (Id::cwd).toString() }.getLocalFile().getFullPathName(), nullptr);
}

void EVEView::invokeSink (const juce::ValueTree& finder)
{
    const auto sink { finder.getProperty (Id::sink).toString() };

    jassert (sink.isEmpty() or sinks.contains (jam::Strings::getView (sink)));

    const auto status { static_cast<int> (finder.getProperty (Id::status)) };
    const auto history { finder.getProperty (Id::history).toString() };

    if (status == jam::FinderComponent::okStatus and history.isNotEmpty())
    {
        const auto isAppended { finderIndex.getHistoryFile (history).appendText (jam::Format::appendNewline (finder.getProperty (Id::query).toString(), {}), false, false, nullptr) };
        jassert (isAppended);
    }

    if (sink.isEmpty())
        getTerminalProcessor().setFinderReport (status, finder.getProperty (Id::key).toString(), finder.getProperty (Id::selection).toString());
    else if (status == jam::FinderComponent::okStatus and sinks.contains (jam::Strings::getView (sink)))
        sinks.get (jam::Strings::getView (sink), finder);

    getTerminalState().setProperty (Id::finderDirectory, juce::String {}, nullptr);
}

int EVEView::getFinderHeight (const juce::File& directory, const jam::StyleCustom& style, int availableHeight) const
{
    static constexpr int parentFolderRows { 1 };

    const auto cappedRows { static_cast<int> (styleManager->getDisplayStyle (Id::finderRows, {})) };
    const auto folderLine { finderIndex.findLine (directory) };
    int rows { cappedRows };

    if (folderLine != jam::ListDocument::absentLine)
    {
        int childRows { parentFolderRows };
        finderIndex.getDocuments().applyToChildren (folderLine, [&childRows] (int) { ++childRows; });
        rows = cappedRows > 0 ? juce::jmin (cappedRows, childRows) : childRows;
    }
    else if (cappedRows <= 0)
    {
        return availableHeight;
    }

    const auto contentHeight { style.getSearchPaneHeight() + style.getPaneBorderSize().getTopAndBottom() + static_cast<float> (rows) * style.getMonoMetrics().cellHeight };

    return juce::jmin (juce::roundToInt (contentHeight), availableHeight);
}

void EVEView::invokeCommand (const juce::Identifier& name)
{
    if (const auto* command { commandManager->getCommandForName (name) })
    {
        applyToTextEditors ([command] (jam::TextEditor& editor)
        {
            editor.invoke (juce::ApplicationCommandTarget::InvocationInfo { command->commandID }, false);
        });
    }
}

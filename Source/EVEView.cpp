#include "EVEView.h"
#include "ShellIntegration.h"

static std::optional<int> getActiveGridLine (const jam::TextEditor& editor, const juce::ValueTree& lists)
{
    const auto gridStart { static_cast<juce::int64> (lists.getProperty (Id::activeGridStart.toJuceIdentifier())) };

    if (lists.getNumChildren() > 0 and editor.hasGridLine (gridStart))
        return editor.getGridLine (gridStart);

    return std::nullopt;
}

static juce::juce_wchar getLinkLabel (std::string_view name, const jam::HashSet<juce::juce_wchar>& used)
{
    static constexpr std::string_view allLetters { "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ" };

    const auto source { jam::String { name } + allLetters };

    for (auto character { juce::CharPointer_UTF8 { source.c_str() } }; not character.isEmpty(); ++character)
        if (juce::CharacterFunctions::isLetter (*character) and *character <= Chars::lowerZ and not used.contains (*character)) return *character;

    return Chars::nullCharacter;
}

static int getLinkLabelColumn (const jam::AttributedString& cells, juce::Range<int> run, std::string_view name, juce::juce_wchar label)
{
    const auto nameLength { static_cast<int> (juce::CharPointer_UTF8 { jam::String { name }.c_str() }.length()) };
    const auto nameStart { juce::jmax (run.getStart(), run.getEnd() - nameLength) };

    for (int column { nameStart }; column < run.getEnd(); ++column)
        if (cells.getCodepoint (column) == static_cast<char32_t> (label)) return column;

    return run.getStart();
}

template <typename Callback>
static bool applyToLinkLabels (const jam::TextEditor& editor, const juce::ValueTree& lists, Callback&& callback)
{
    const auto page { static_cast<int> (editor.getValueTree().getProperty (Id::page.toJuceIdentifier())) };
    int linkPage { 0 };
    jam::HashSet<juce::juce_wchar> used;

    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
    {
        const auto& cells { editor.getCells (*line) };
        const auto& links { cells.getLinks() };

        for (const auto& [run, ordinal] : cells.getLinkRuns())
        {
            const auto& link { links.at (ordinal) };
            const auto fileName { jam::String { juce::URL { link.uri.toJuceString() }.getFileName() } };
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
    const auto target { lists.getChild (lists.indexOf (lists.getChildWithProperty (Id::value.toJuceIdentifier(), lists.getProperty (Id::activeGridStart.toJuceIdentifier()))) + direction) };

    if (target.isValid())
        lists.setProperty (Id::activeGridStart.toJuceIdentifier(), target.getProperty (Id::value.toJuceIdentifier()), nullptr);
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
        editorState.setProperty (Id::page.toJuceIdentifier(), static_cast<int> (editorState.getProperty (Id::page.toJuceIdentifier())) + 1, nullptr);

        if (not applyToLinkLabels (editor, lists, [] (juce::Point<int>, juce::juce_wchar) { return true; }))
            editorState.setProperty (Id::page.toJuceIdentifier(), 0, nullptr);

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
    , messageOverlay (newModel.getOrCreateComponentState (jam::String::toTag (Id::message)), [this] { return theme->getMonoFont(); })
{
    registerTerminalEvents();
    registerFinderEvents();
    initialise (layout.getOrCreateSettings());
    addCommands();
    addChildComponent (messageOverlay);
    setConstrainer (this);
    setScaling();

    registry->callbacks.get (jam::String::toTag (Id::message), static_cast<juce::Component&> (*this));
    getTerminalState().setProperty (Id::markdownFile.toJuceIdentifier(), juce::String {}, nullptr);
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

    const auto zoom { static_cast<float> (getTerminalState().getProperty (Id::zoom.toJuceIdentifier())) };

    view->setBounds (jam::ViewEditor::getViewBounds (model, getLocalBounds(), zoom));
    view->setTransform (juce::AffineTransform::scale (zoom));
    messageOverlay.setBounds (getLocalBounds());

    for (const auto& ephemeral : ephemerals)
        ephemeral->setBounds (getLocalBounds());
}

void EVEView::lookAndFeelChanged()
{
    jam::PluginEditor::lookAndFeelChanged();
    getTerminalState().setProperty (Id::background.toJuceIdentifier(), juce::var { static_cast<juce::int64> (findColour (juce::ResizableWindow::backgroundColourId).getARGB()) }, nullptr);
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
    const auto text { getTerminalProcessor().getQuotedPaths (jam::Strings::fromJuceStringArray (files)) };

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
    if (isShowing() and static_cast<bool> (getTerminalState().getProperty (Id::focus.toJuceIdentifier())))
        grabKeyboardFocus();
}

bool EVEView::keyPressed (const juce::KeyPress& key)
{
    auto markdownState { getOrCreateMarkdownState() };

    return commandManager->invokeKey (key, markdownState, false) or markdownState.hasProperty (Id::mode.toJuceIdentifier());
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
        tree.setProperty (Id::width.toJuceIdentifier(), getWidth(), nullptr);
        tree.setProperty (Id::height.toJuceIdentifier(), getHeight(), nullptr);
    }, terminal);
}

void EVEView::setResizing (bool newIsResizing)
{
    applyToTextEditors ([this, newIsResizing] (jam::TextEditor& editor)
    {
        model.getOrCreateComponentProperty (jam::Strings::getView (editor.getComponentID()), Id::isResizing).setValue (newIsResizing);
    });
}

bool EVEView::isResizing() const
{
    bool isAnyResizing { false };

    applyToTextEditors ([&isAnyResizing] (jam::TextEditor& editor)
    {
        isAnyResizing = isAnyResizing or static_cast<bool> (editor.getValueTree().getProperty (Id::isResizing.toJuceIdentifier()));
    });

    return isAnyResizing;
}

void EVEView::timerCallback() { resizeEnd(); }

void EVEView::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    const jam::Identifier propertyId { property };
    if (tree.hasType (jam::Identifier::toType (Id::terminal).toJuceIdentifier()) and terminalEvents.contains (propertyId))
        terminalEvents.get (propertyId, tree);

    if (tree.hasType (jam::Identifier::toType (Id::finder).toJuceIdentifier()) and finderEvents.contains (propertyId))
        finderEvents.get (propertyId, tree);

    if (tree.hasType (jam::Identifier::toType (Id::gridStarts).toJuceIdentifier()) and propertyId == Id::activeGridStart)
    {
        applyToTextEditors ([&tree] (jam::TextEditor& editor)
        {
            if (editor.getMode() == map::EditorMode::open)
            {
                editor.getValueTree().setProperty (Id::page.toJuceIdentifier(), 0, nullptr);
                setViewToList (editor, tree);
                editor.repaint();
            }
        });
    }

    jam::PluginEditor::valueTreePropertyChanged (tree, property);
}

void EVEView::registerTerminalEvents()
{
    terminalEvents.add (Id::numCommands, [this] (const jam::Identifier&, const juce::ValueTree&)
    {
        getTerminalProcessor().applyCommands ([this] (const jam::Identifier& name) { invokeCommand (name); });
    });

    terminalEvents.add (Id::numFinderRequests, [this] (const jam::Identifier&, const juce::ValueTree&)
    {
        getTerminalProcessor().applyFinderRequests ([this] (std::string_view request) { setFinderRequest (request, {}); });
    });

    for (const auto& id : { Id::numGridEvents, Id::firstLine })
        terminalEvents.add (id, [this] (const jam::Identifier&, const juce::ValueTree&) { getTerminalProcessor().setGridEvents(); });

    terminalEvents.add (Id::clipboard, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        getTerminalProcessor().copyToClipboard (static_cast<juce::int64> (terminal.getProperty (Id::clipboard.toJuceIdentifier())));
    });

    terminalEvents.add (Id::shellExited, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<bool> (terminal.getProperty (Id::shellExited.toJuceIdentifier())))
        {
            messageOverlay.showMessage (Id::failShellExited);
            commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
        }
    });

    terminalEvents.add (Id::shellNotFound, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        const auto program { jam::String { terminal.getProperty (Id::shellNotFound.toJuceIdentifier()).toString() } };

        if (program.isNotEmpty())
            messageOverlay.showMessage (Id::failShellNotFound + program);
    });

    terminalEvents.add (Id::zoom, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        setZoom (static_cast<float> (terminal.getProperty (Id::zoom.toJuceIdentifier())));
        resized();
    });

    terminalEvents.add (Id::width, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        setSize (static_cast<int> (terminal.getProperty (Id::width.toJuceIdentifier())), getHeight());
    });

    terminalEvents.add (Id::height, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        setSize (getWidth(), static_cast<int> (terminal.getProperty (Id::height.toJuceIdentifier())));
    });

    terminalEvents.add (Id::markdownFile, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        const auto path { terminal.getProperty (Id::markdownFile.toJuceIdentifier()).toString() };
        const auto hadFocus { hasKeyboardFocus (true) };

        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addMarkdown (juce::File { path }, hadFocus);
        }
        else
        {
            getOrCreateMarkdownState().removeProperty (Id::mode.toJuceIdentifier(), nullptr);

            if (hadFocus)
                grabKeyboardFocus();
        }
    });

    terminalEvents.add (Id::focus, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<bool> (terminal.getProperty (Id::focus.toJuceIdentifier())))
        {
            if (isShowing())
                grabKeyboardFocus();
        }
        else if (terminal.getProperty (Id::finderDirectory.toJuceIdentifier()).toString().isNotEmpty())
        {
            jam::dismissAllActiveMenus();
        }
    });

    terminalEvents.add (Id::finderDirectory, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        const auto path { terminal.getProperty (Id::finderDirectory.toJuceIdentifier()).toString() };
        jam::dismissAllActiveMenus();
        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addFinder (juce::File { path });
        }
        else
        {
            if (isShowing() and static_cast<bool> (terminal.getProperty (Id::focus.toJuceIdentifier())))
                grabKeyboardFocus();
        }
    });

    sinks.add (Id::open.toStringView(), [this] (const std::string_view&, const juce::ValueTree& finder)
    {
        if (static_cast<int> (finder.getProperty (Id::mode.toJuceIdentifier())) == static_cast<int> (map::EditorMode::fuzzy))
        {
            auto paths (jam::Strings::fromLines (jam::Strings::getView (finder.getProperty (Id::selection.toJuceIdentifier()).toString())));
            paths.removeEmptyStrings();
            const auto jucePaths { paths.toJuceStringArray() };

            if (isInterestedInFileDrag (jucePaths))
                filesDropped (jucePaths, 0, 0);
        }
        else
        {
            const auto file { finderIndex.getFile (jam::DirectoryDocument::rootLine).getChildFile (jam::Strings::fromLines (jam::Strings::getView (finder.getProperty (Id::selection.toJuceIdentifier()).toString())).at (0).toJuceString()) };

            getTerminalState().setProperty (Id::url.toJuceIdentifier(), juce::URL { file }.toString (false), nullptr);
            getTerminalState().setProperty (Id::finderDirectory.toJuceIdentifier(), juce::String {}, nullptr);
            openFile();
        }
    });

#if JAM_USING_PROFILER
    terminalEvents.add (Id::numPrompts, [this] (const jam::Identifier&, const juce::ValueTree& terminal)
    {
        if (static_cast<int> (terminal.getProperty (Id::numPrompts.toJuceIdentifier())) == 1)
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
    finderEvents.add (Id::status, [] (const jam::Identifier&, const juce::ValueTree& finder)
    {
        if (finder.hasProperty (Id::status.toJuceIdentifier()) and static_cast<int> (finder.getProperty (Id::status.toJuceIdentifier())) != jam::FinderComponent::runningStatus)
            jam::dismissAllActiveMenus();
    });

    finderEvents.add (Id::numFinderSnapshots, [this] (const jam::Identifier&, const juce::ValueTree&)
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
        r.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::button));
        r.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::up),
                                             jam::Strings { BinaryData::getString (files::upNormal),
                                                            BinaryData::getString (files::upOver),
                                                            BinaryData::getString (files::upDown),
                                                            "",
                                                            "",
                                                            "",
                                                            "",
                                                            "" });
        r.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::down),
                                             jam::Strings { BinaryData::getString (files::downNormal),
                                                            BinaryData::getString (files::downOver),
                                                            BinaryData::getString (files::downDown),
                                                            "",
                                                            "",
                                                            "",
                                                            "",
                                                            "" });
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
        r.registerComponent<juce::Label> (jam::Strings::getView (Id::label));
        r.registerComponent<jam::Selector> (jam::Strings::getView (Id::selector));
        r.registerComponent<jam::TextEditor> (jam::Strings::getView (Id::textEditor));
        r.registerComponent<jam::ImagePreviewComponent> (jam::Strings::getView (Id::imagePreviewComponent));
        r.registerComponent<jam::TextEditor> (jam::Strings::getView (Id::markdown));

        r.registerConfig<jam::Selector, &addAppearanceItemList> (Id::selector, jam::Identifier::toType (Id::appearance));
        r.registerConfig<jam::Selector, &addUIScaleItemList> (Id::selector, jam::Identifier::toType (Id::UIScale));
    };

    registration.events = [] (jam::Registry& r)
    {
        r.bindEvent.add (
            Id::textEditor,
            [] (const jam::String&, juce::Component* component, jam::ViewManager::Events* chainEvents, std::string_view eventName, std::string_view)
            {
                auto* textEditor { static_cast<jam::TextEditor*> (component) };

                textEditor->bindToEvents (chainEvents->at (jam::Identifier { eventName }));
            });
    };

    registration.styles = [] (jam::Registry& r)
    {
        r.registerStyle<jam::StyleTerminal> (jam::Strings::getView (Id::textEditor));
        r.registerStyle<jam::StyleMarkdown> (jam::Strings::getView (Id::markdown));
    };

    registration.makeContent = [] (jam::Registry& r)
    {
        r.makeContent.add (
            Id::settings,
            [] (const jam::String&, jam::AudioModel& modelToUse, juce::LookAndFeel& lookAndFeel)
            {
                return jam::ViewSettings::create (modelToUse, lookAndFeel, *jam::HtmlDocument::getOrCreate (files::settingsLayout));
            });
    };
}

void EVEView::registerCallbacks()
{
    registry->callbacks.add (jam::String::toTag (Id::UIScale),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).resized();
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::openFile),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).openFile();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::markdown),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };
                                 const auto url { editor.getUrl() };

                                 if (url.isLocalFile())
                                     editor.getTerminalState().setProperty (Id::markdownFile.toJuceIdentifier(), url.getLocalFile().getFullPathName(), nullptr);
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::dismiss),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 if (editor.getTerminalState().getProperty (Id::markdownFile.toJuceIdentifier()).toString().isNotEmpty())
                                     editor.getTerminalState().setProperty (Id::markdownFile.toJuceIdentifier(), juce::String {}, nullptr);
                                 else
                                     editor.commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomIn),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 editor.setZoom (static_cast<float> (editor.getTerminalState().getProperty (Id::zoom.toJuceIdentifier())) + static_cast<float> (editor.styleManager->getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomOut),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 editor.setZoom (static_cast<float> (editor.getTerminalState().getProperty (Id::zoom.toJuceIdentifier())) - static_cast<float> (editor.styleManager->getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomReset),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).setZoom (1.0f);
                             });

    registry->callbacks.add (jam::String::toTag (Id::message),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };
                                 const auto errors { jam::String { editor.model.getOrCreateComponentProperty (jam::String::toTag (Id::message), Id::value).toString() } };

                                 if (errors.isNotEmpty())
                                     editor.messageOverlay.showMessage (errors);
                             });

    registry->callbacks.add (jam::String::toTag (Id::historyCapacity),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 auto& editor { static_cast<EVEView&> (c) };

                                 jam::MessageBox::historyCleared (&editor);
                                 editor.clearHistory();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::open),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).applyToTextEditors ([] (jam::TextEditor& editor) { editor.setMode (map::EditorMode::open); });
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listDown),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static constexpr int nextEntry { 1 };
                                 setActiveGridStart (static_cast<EVEView&> (c).getGridStarts(), nextEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listUp),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static constexpr int previousEntry { -1 };
                                 setActiveGridStart (static_cast<EVEView&> (c).getGridStarts(), previousEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::finder),
                             [] (const jam::String&, juce::Component& c)
                             {
                                 static_cast<EVEView&> (c).setFinderRequest ({}, jam::Strings::getView (Id::open.toString()));
                             });
}

void EVEView::initialiseView()
{
    auto& terminalProcessor { getTerminalProcessor() };
    const auto terminal { getTerminalState() };
    const auto zoom { static_cast<float> (terminal.getProperty (Id::zoom.toJuceIdentifier())) };
    const auto viewBounds { jam::ViewEditor::getViewBounds (model, { static_cast<int> (terminal.getProperty (Id::width.toJuceIdentifier())), static_cast<int> (terminal.getProperty (Id::height.toJuceIdentifier())) }, zoom) };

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
                                 target.getValueTree().setProperty (Id::page.toJuceIdentifier(), 0, nullptr);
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
    return getTerminalState().getChildWithName (jam::Identifier::toType (Id::gridStarts).toJuceIdentifier());
}

juce::ValueTree EVEView::getViewDefaultKeys() const
{
    auto keys { jam::TextEditor::getDefaultKeys() };
    keys.appendChild (juce::ValueTree { Id::open.toJuceIdentifier(), { { Id::value.toJuceIdentifier(), "o" }, { Id::mode.toJuceIdentifier(), "terminal" }, { Id::layer.toJuceIdentifier(), "prefix" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::listDown.toJuceIdentifier(), { { Id::value.toJuceIdentifier(), "ctrl+shift+j" }, { Id::mode.toJuceIdentifier(), "open" }, { Id::layer.toJuceIdentifier(), "" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::listUp.toJuceIdentifier(), { { Id::value.toJuceIdentifier(), "ctrl+shift+k" }, { Id::mode.toJuceIdentifier(), "open" }, { Id::layer.toJuceIdentifier(), "" } } }, nullptr);
    keys.appendChild (juce::ValueTree { Id::defaultMode.toJuceIdentifier(), { { Id::value.toJuceIdentifier(), "escape" }, { Id::mode.toJuceIdentifier(), "open" }, { Id::layer.toJuceIdentifier(), "" } } }, nullptr);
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
    jam::CommandManager::setInfo (result, jam::Strings::getView (name.toString()));
}

void EVEView::setScaling()
{
    const auto terminal { getTerminalState() };

    setResizable (true, false);
    setSize (static_cast<int> (terminal.getProperty (Id::width.toJuceIdentifier())), static_cast<int> (terminal.getProperty (Id::height.toJuceIdentifier())));
}

void EVEView::setZoom (float newZoom)
{
    static constexpr float minimumZoom { 0.25f };
    static constexpr float maximumZoom { 4.0f };

    getTerminalState().setProperty (Id::zoom.toJuceIdentifier(), juce::jlimit (minimumZoom, maximumZoom, newZoom), nullptr);
}

void EVEView::addCommands()
{
    const auto keysSheet { jam::Identifier::toType (Id::keys) };
    const auto config { styleManager->getConfig (keysSheet) };
    juce::ValueTree keys { keysSheet.toJuceIdentifier() };

    for (const auto& defaultKey : getViewDefaultKeys())
        if (not config.getChildWithName (jam::Identifier::toType (jam::Identifier { defaultKey.getType() }).toJuceIdentifier()).isValid())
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
    const auto nameText { commandManager->getNameOfCommand (info.commandID) };
    const auto name { jam::Strings::getView (nameText) };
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
    return model.state.getChildWithName (jam::Identifier::toType (Id::terminal).toJuceIdentifier());
}

juce::ValueTree EVEView::getOrCreateMarkdownState() const
{
    return model.getOrCreateComponentState (jam::String::toTag (Id::markdown));
}

void EVEView::clearHistory()
{
    getTerminalProcessor().clearHistory();
}

jam::String EVEView::getOpenCommand (const juce::File& file) const
{
    const auto table { styleManager->getConfig (jam::Identifier::toType (Id::openWith)) };
    const auto extension { file.getFileExtension() };
    const auto key { file.isDirectory() ? jam::Identifier::toType (Id::directory)
                                        : jam::Identifier::toType (jam::Identifier { jam::String { extension.isEmpty() ? file.getFileName() : extension } }) };

    return jam::String { table.getProperty (key.toJuceIdentifier(), table.getProperty (jam::Identifier::toType (Id::any).toJuceIdentifier())).toString() };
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
    const auto path { jam::String { file.getFullPathName() } };
    const auto value { getOpenCommand (file) };
    const auto* command { value.isEmpty() ? nullptr : commandManager->getCommandForName (jam::Identifier { value }) };
    const auto isBusy { static_cast<bool> (terminal.getProperty (Id::isRecording.toJuceIdentifier())) or static_cast<bool> (terminal.getProperty (Id::alternateScreen.toJuceIdentifier())) };

    if (file.exists())
    {
        if (command != nullptr) commandManager->invokeDirectly (command->commandID, false);
        else if (value.isEmpty() or isBusy or ShellIntegration::hasControlByte (path)) file.startAsProcess();
        else
        {
            applyToTextEditors ([] (jam::TextEditor& editor) { editor.setMode (map::EditorMode::terminal); });
            getTerminalProcessor().setOpenCommand (value, path);
        }
    }
    else
    {
        messageOverlay.showMessage (Id::failNoOpenFile + jam::String { file.getFileName() }.quoted (Chars::singleQuote));
    }
}

juce::URL EVEView::getUrl() const
{
    return juce::URL { getTerminalState().getProperty (Id::url.toJuceIdentifier()).toString() };
}

void EVEView::addMarkdown (const juce::File& file, bool shouldGrabFocus)
{
    static constexpr int firstFocusOrder { 1 };

    const juce::MemoryMappedFile source { file, juce::MemoryMappedFile::readOnly };

    if (source.getData() != nullptr)
    {
        const std::string_view text { static_cast<const char*> (source.getData()), source.getSize() };

        if (auto document { jam::MarkdownDocument::parse (text, jam::String { file.getFullPathName() }) }; document != nullptr)
        {
            const auto markdownType { Id::markdown.toString() };
            auto* markdown { static_cast<jam::TextEditor*> (jam::ViewManager::addComponent (ephemerals,
                                                                                            ephemeralStyles,
                                                                                            jam::Registry::getInstance(),
                                                                                            jam::Strings::getView (markdownType),
                                                                                            std::string_view {},
                                                                                            jam::Strings::getView (markdownType),
                                                                                            std::string_view {},
                                                                                            std::string_view {},
                                                                                            model.getAppearance(),
                                                                                            jam::Strings::getView (markdownType))) };

            addAndMakeVisible (markdown);
            markdown->setBounds (getLocalBounds());
            markdown->setDocument (std::move (*document));
            markdown->setWantsKeyboardFocus (true);
            markdown->setExplicitFocusOrder (firstFocusOrder);
            markdown->toFront (shouldGrabFocus);
            messageOverlay.toFront (false);
            getOrCreateMarkdownState().setProperty (Id::mode.toJuceIdentifier(), static_cast<int> (map::EditorMode::panel), nullptr);
        }
        else
        {
            getTerminalState().setProperty (Id::markdownFile.toJuceIdentifier(), juce::String {}, nullptr);
            messageOverlay.showMessage (jam::Strings::getView (jam::MarkdownDocument::isValid (text, jam::String { file.getFullPathName() }).getErrorMessage()));
        }
    }
    else
    {
        getTerminalState().setProperty (Id::markdownFile.toJuceIdentifier(), juce::String {}, nullptr);
        messageOverlay.showMessage (Id::failNoOpenFile + jam::String { file.getFileName() }.quoted (Chars::singleQuote));
    }
}

void EVEView::addFinder (const juce::File& directory)
{
    auto finderState { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };
    finderState.setProperty (Id::directory.toJuceIdentifier(), directory.getFullPathName(), nullptr);

    auto& finderStyle { *ephemeralStyles.add (jam::ViewManager::getStyle (jam::Registry::getInstance(), jam::Strings::getView (Id::textEditor.toString()), model.getAppearance())) };
    auto& previewStyle { *ephemeralStyles.add (jam::ViewManager::getStyle (jam::Registry::getInstance(), jam::Strings::getView (Id::markdown.toString()), model.getAppearance())) };
    jam::ViewManager::addComponent (ephemerals,
                                    ephemeralStyles,
                                    jam::Registry::getInstance(),
                                    std::make_unique<jam::FinderComponent> (getTerminalProcessor().getModel(), finderIndex, finderStyle, previewStyle),
                                    jam::Strings::getView (Id::finder.toString()),
                                    std::string_view {},
                                    std::string_view {},
                                    std::string_view {},
                                    std::string_view {},
                                    model.getAppearance(),
                                    jam::String::toTag (Id::finder));

    setFinderMenu();
}

void EVEView::setFinderMenu()
{
    const auto finderState { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };
    const juce::File directory { finderState.getProperty (Id::directory.toJuceIdentifier()).toString() };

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
                                       auto finderState { view->getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };

                                       if (static_cast<int> (finderState.getProperty (Id::status.toJuceIdentifier())) == jam::FinderComponent::runningStatus)
                                           finderState.setProperty (Id::status.toJuceIdentifier(), jam::FinderComponent::interruptStatus, nullptr);

                                       view->invokeSink (finderState);
                                   }, this),
                                   false);
    finder.grabKeyboardFocus();
}

void EVEView::setFinderRequest (std::string_view arguments, std::string_view sink)
{
    auto terminal { getTerminalState() };
    auto finder { getTerminalProcessor().getModel().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };

    terminal.setProperty (Id::finderDirectory.toJuceIdentifier(), juce::String {}, nullptr);

    for (const auto& [ordinal, id] : finderRequest->get())
    {
        if (const auto value { jam::TerminalProcessor::getArgumentValue (arguments, id.toStringView()) }; not value.empty())
            jam::TerminalProcessor::applyToDecodedText (value, [&finder, &id = id] (std::string_view decoded) { finder.setProperty (id.toJuceIdentifier(), jam::Strings::fromView (decoded).toJuceString(), nullptr); });
        else
            finder.removeProperty (id.toJuceIdentifier(), nullptr);
    }

    finder.setProperty (Id::sink.toJuceIdentifier(), jam::String { sink }.toJuceString(), nullptr);
    const auto requestedDirectory { finder.getProperty (finderRequest->get (static_cast<int> (map::FinderRequest::directory)).toJuceIdentifier()).toString() };

    terminal.setProperty (Id::finderDirectory.toJuceIdentifier(), requestedDirectory.isNotEmpty() ? requestedDirectory : juce::URL { terminal.getProperty (Id::cwd.toJuceIdentifier()).toString() }.getLocalFile().getFullPathName(), nullptr);
}

void EVEView::invokeSink (const juce::ValueTree& finder)
{
    const auto sink { finder.getProperty (Id::sink.toJuceIdentifier()).toString() };

    jassert (sink.isEmpty() or sinks.contains (jam::Strings::getView (sink)));

    const auto status { static_cast<int> (finder.getProperty (Id::status.toJuceIdentifier())) };
    const auto history { jam::String { finder.getProperty (Id::history.toJuceIdentifier()).toString() } };

    if (status == jam::FinderComponent::okStatus and history.isNotEmpty())
    {
        const auto isAppended { finderIndex.getHistoryFile (history).appendText (jam::String::appendNewline (jam::Strings::getView (finder.getProperty (Id::query.toJuceIdentifier()).toString()), {}).toJuceString(), false, false, nullptr) };
        jassert (isAppended);
    }

    if (sink.isEmpty())
        getTerminalProcessor().setFinderReport (status, jam::Strings::getView (finder.getProperty (Id::key.toJuceIdentifier()).toString()), jam::Strings::getView (finder.getProperty (Id::selection.toJuceIdentifier()).toString()));
    else if (status == jam::FinderComponent::okStatus and sinks.contains (jam::Strings::getView (sink)))
        sinks.get (jam::Strings::getView (sink), finder);
    getTerminalState().setProperty (Id::finderDirectory.toJuceIdentifier(), juce::String {}, nullptr);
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

void EVEView::invokeCommand (const jam::Identifier& name)
{
    if (const auto* command { commandManager->getCommandForName (name) })
    {
        applyToTextEditors ([command] (jam::TextEditor& editor)
        {
            editor.invoke (juce::ApplicationCommandTarget::InvocationInfo { command->commandID }, false);
        });
    }
}

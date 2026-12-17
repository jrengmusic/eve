#include "EVEView.h"
#include "ShellIntegration.h"

static std::optional<int> getActiveGridLine (const jam::TextEditor& editor, const jam::Properties& lists)
{
    const auto gridStart { jam::PropertyConvert::toInt64 (lists.getProperty (Id::activeGridStart)) };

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
    const auto nameStart { jam::findMaximum (run.getStart(), run.getEnd() - nameLength) };

    for (int column { nameStart }; column < run.getEnd(); ++column)
        if (cells.getCodepoint (column) == static_cast<char32_t> (label)) return column;

    return run.getStart();
}

template <typename Callback>
static bool applyToLinkLabels (const jam::TextEditor& editor, const jam::Properties& lists, Callback&& callback)
{
    const auto page { jam::PropertyConvert::toInt (lists.getProperty (Id::page)) };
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

static void setViewToList (jam::TextEditor& editor, const jam::Properties& lists)
{
    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
        editor.setViewToBounds (editor.getCellBounds (*line, 0));
}

static void setActiveGridStart (jam::Properties lists, int direction)
{
    const auto target { lists.getChild (lists.indexOf (lists.getChildWithProperty (Id::value, lists.getProperty (Id::activeGridStart))) + direction) };

    if (target.isValid())
        lists.setProperty (Id::activeGridStart, target.getProperty (Id::value), nullptr);
}

static bool setOpenKey (jam::TextEditor& editor, jam::Properties lists, const jam::KeyPress& key)
{
    const auto isModified { key.getModifiers().isCtrlDown() or key.getModifiers().isCommandDown() };
    const auto isPageKey { not isModified and key.getKeyCode() == jam::KeyPress::tabKey };
    juce::Point<int> cell;
    const auto isLabel { not isPageKey and not isModified and applyToLinkLabels (editor, lists, [&cell, character = key.getTextCharacter()] (juce::Point<int> link, juce::juce_wchar label)
    {
        cell = link;
        return label == character;
    }) };

    if (isPageKey)
    {
        lists.setProperty (Id::page, jam::PropertyValue { jam::PropertyConvert::toInt (lists.getProperty (Id::page)) + 1 }, nullptr);
        if (not applyToLinkLabels (editor, lists, [] (juce::Point<int>, juce::juce_wchar) { return true; }))
            lists.setProperty (Id::page, jam::PropertyValue { 0 }, nullptr);

        editor.repaint();
    }
    if (isLabel)
    {
        editor.setModeToDefault();
        editor.setLink (cell);
    }

    return isPageKey or isLabel;
}

static void paintOpenMode (jam::Graphics& g, const jam::TextEditor& editor, const jam::Properties& lists)
{
    if (const auto line { getActiveGridLine (editor, lists) }; line.has_value())
        editor.paintLineHighlight (g, *line);

    g.setFont (editor.getStyle().getMonoBoldFont());

    applyToLinkLabels (editor, lists, [&editor, &g] (juce::Point<int> cell, juce::juce_wchar label)
    {
        const auto bounds { editor.getCellBounds (cell.y, cell.x) };

        g.setColour (editor.findColour (jam::TextEditor::linkLabelBackgroundColourId));
        g.fillRect (bounds);
        g.setColour (editor.findColour (jam::TextEditor::linkLabelTextColourId));
        g.drawText (jam::String::charToString (label), bounds, juce::Justification::centred, false);

        return false;
    });
}

EVEView::EVEView (jam::AudioModel& newModel,
                  jam::PluginEditorLayout& newLayout,
                  juce::AudioProcessor& processorToConnectTo)
    : jam::PluginEditor (processorToConnectTo, newModel, newLayout)
    , messageOverlay (newModel.getOrCreateComponentState (jam::String::toTag (Id::message)), [this] { return styleManager->getDefaultStyle().getMonoFont(); })
{
    registerTerminalEvents();
    registerFinderEvents();
    initialise (layout.getOrCreateSettings());
    addCommands();
    root.addChildComponent (messageOverlay);
    root.addKeyListener (this);
    setConstrainer (this);
    setScaling();

    registry->callbacks.get (jam::String::toTag (Id::message), root);
    getTerminalState().setProperty (Id::markdownFile, jam::String {}, nullptr);
}

EVEView::~EVEView()
{
    root.removeKeyListener (this);
#if JAM_USING_PROFILER
    editorDelete.emplace (Id::editorDelete);
#endif
}

void EVEView::resized()
{
    setRootBounds();

    if (isTimerRunning() or not isResizing())
    {
        setResizing (true);
        startTimer (coalesceWindowTimeMs);
    }

    const auto zoom { jam::PropertyConvert::toFloat (getTerminalState().getProperty (Id::zoom)) };
    view->setBounds (jam::ViewEditor::getViewBounds (model, getLocalBounds(), zoom));
    view->setTransform (juce::AffineTransform::scale (zoom));
    messageOverlay.setBounds (getLocalBounds());

    for (const auto& ephemeral : ephemerals)
        ephemeral->setBounds (getLocalBounds());
}

void EVEView::styleSheetChanged()
{
    jam::PluginEditor::styleSheetChanged();
    getTerminalState().setProperty (Id::background, jam::PropertyValue { static_cast<int64_t> (root.findColour (map::ColourId::resizableWindowBackgroundColourId).getARGB()) }, nullptr);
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

void EVEView::parentHierarchyChanged()
{
    jam::PluginEditor::parentHierarchyChanged();

    if (isShowing() and jam::PropertyConvert::toBool (getTerminalState().getProperty (Id::focus)))
        root.grabKeyboardFocus();
}

bool EVEView::keyPressed (const jam::KeyPress& key, jam::Component*)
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

    getEVEProcessor().applyRule (Id::size, [this] (jam::Properties& tree)
    {
        tree.setProperty (Id::width, getWidth(), nullptr);
        tree.setProperty (Id::height, getHeight(), nullptr);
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
        isAnyResizing = isAnyResizing or jam::PropertyConvert::toBool (editor.getProperties().getProperty (Id::isResizing));
    });

    return isAnyResizing;
}

void EVEView::timerCallback()
{
    resizeEnd();
}

void EVEView::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    const jam::Identifier propertyId { property };

    if (tree.hasType (jam::Identifier::toType (Id::terminal)) and terminalEvents.contains (propertyId))
        terminalEvents.get (propertyId, tree);

    if (tree.hasType (jam::Identifier::toType (Id::finder)) and finderEvents.contains (propertyId))
        finderEvents.get (propertyId, tree);

    if (tree.hasType (jam::Identifier::toType (Id::gridStarts)) and propertyId == Id::activeGridStart)
    {
        applyToTextEditors ([&tree] (jam::TextEditor& editor)
        {
            if (editor.getMode() == map::EditorMode::open)
            {
                tree.setProperty (Id::page, jam::PropertyValue { 0 }, nullptr);
                setViewToList (editor, tree);
                editor.repaint();
            }
        });
    }

    jam::PluginEditor::propertyChanged (tree, property);
}

void EVEView::registerTerminalEvents()
{
    terminalEvents.add (Id::numCommands, [this] (const jam::Identifier&, const jam::Properties&)
    {
        getTerminalProcessor().applyCommands ([this] (const jam::Identifier& name) { invokeCommand (name); });
    });

    terminalEvents.add (Id::numFinderRequests, [this] (const jam::Identifier&, const jam::Properties&)
    {
        getTerminalProcessor().applyFinderRequests ([this] (std::string_view request) { setFinderRequest (request, {}); });
    });

    for (const auto& id : { Id::numGridEvents, Id::firstLine })
        terminalEvents.add (id, [this] (const jam::Identifier&, const jam::Properties&) { getTerminalProcessor().setGridEvents(); });

    terminalEvents.add (Id::clipboard, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        getTerminalProcessor().copyToClipboard (jam::PropertyConvert::toInt64 (terminal.getProperty (Id::clipboard)));
    });

    terminalEvents.add (Id::shellExited, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        if (jam::PropertyConvert::toBool (terminal.getProperty (Id::shellExited)))
        {
            messageOverlay.showMessage (Id::failShellExited);
            commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
        }
    });

    terminalEvents.add (Id::shellNotFound, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        const auto program { jam::PropertyConvert::toString (terminal.getProperty (Id::shellNotFound)) };

        if (program.isNotEmpty())
            messageOverlay.showMessage (Id::failShellNotFound + program);
    });

    terminalEvents.add (Id::zoom, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        setZoom (jam::PropertyConvert::toFloat (terminal.getProperty (Id::zoom)));
        resized();
    });

    terminalEvents.add (Id::width, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        setSize (jam::PropertyConvert::toInt (terminal.getProperty (Id::width)), getHeight());
    });

    terminalEvents.add (Id::height, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        setSize (getWidth(), jam::PropertyConvert::toInt (terminal.getProperty (Id::height)));
    });

    terminalEvents.add (Id::markdownFile, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        const auto path { jam::PropertyConvert::toString (terminal.getProperty (Id::markdownFile)) };
        const auto hadFocus { root.hasKeyboardFocus (true) };

        jam::dismissAllActiveMenus();
        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addMarkdown (juce::File { path.toJuceString() }, hadFocus);
        }
        else
        {
            getOrCreateMarkdownState().removeProperty (Id::mode, nullptr);

            if (hadFocus)
                root.grabKeyboardFocus();
        }
    });

    terminalEvents.add (Id::focus, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        if (jam::PropertyConvert::toBool (terminal.getProperty (Id::focus)))
        {
            if (isShowing())
                root.grabKeyboardFocus();
        }
        else
        {
            root.giveAwayKeyboardFocus();

            if (jam::PropertyConvert::toString (terminal.getProperty (Id::finderDirectory)).isNotEmpty())
                jam::dismissAllActiveMenus();
        }
    });

    terminalEvents.add (Id::finderDirectory, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        const auto path { jam::PropertyConvert::toString (terminal.getProperty (Id::finderDirectory)) };
        jam::dismissAllActiveMenus();
        ephemerals.clear();
        ephemeralStyles.clear();

        if (path.isNotEmpty())
        {
            addFinder (juce::File { path.toJuceString() });
        }
        else
        {
            if (isShowing() and jam::PropertyConvert::toBool (terminal.getProperty (Id::focus)))
                root.grabKeyboardFocus();
        }
    });

    sinks.add (Id::open.toStringView(), [this] (const std::string_view&, const jam::Properties& finder)
    {
        if (jam::PropertyConvert::toInt (finder.getProperty (Id::mode)) == static_cast<int> (map::EditorMode::fuzzy))
        {
            auto paths (jam::Strings::fromLines (jam::PropertyConvert::toString (finder.getProperty (Id::selection))));
            paths.removeEmptyStrings();
            const auto jucePaths { paths.toJuceStringArray() };

            if (isInterestedInFileDrag (jucePaths))
                filesDropped (jucePaths, 0, 0);
        }
        else
        {
            const auto file { finderIndex.getFile (jam::DirectoryDocument::rootLine).getChildFile (jam::Strings::fromLines (jam::PropertyConvert::toString (finder.getProperty (Id::selection))).at (0).toJuceString()) };

            getTerminalState().setProperty (Id::url, jam::String { juce::URL { file }.toString (false) }, nullptr);
            getTerminalState().setProperty (Id::finderDirectory, jam::String {}, nullptr);
            openFile();
        }
    });

#if JAM_USING_PROFILER
    terminalEvents.add (Id::numPrompts, [this] (const jam::Identifier&, const jam::Properties& terminal)
    {
        if (jam::PropertyConvert::toInt (terminal.getProperty (Id::numPrompts)) == 1)
        {
            root.repaint();

            if (auto* peer { root.getPeer() }; peer != nullptr)
                peer->performAnyPendingRepaintsNow();

            getEVEProcessor().applyRule (Id::promptPainted, [this] { commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true); });
        }
    });
#endif
}

void EVEView::registerFinderEvents()
{
    finderEvents.add (Id::status, [] (const jam::Identifier&, const jam::Properties& finder)
    {
        if (finder.hasProperty (Id::status) and jam::PropertyConvert::toInt (finder.getProperty (Id::status)) != jam::FinderComponent::runningStatus)
            jam::dismissAllActiveMenus();
    });

    finderEvents.add (Id::numFinderSnapshots, [this] (const jam::Identifier&, const jam::Properties&)
    {
        setFinderMenu();
    });
}

void EVEView::initialiseTheme (const jam::Properties& settings)
{
    styleManager.create (layout.fonts, settings);
    jam::StyleManager::setAppearance (styleManager->getDefaultStyle(), model.getAppearance());
}

void EVEView::initialiseRegistry()
{
    jam::Registry::Registration registration;

    registerButtons (registration);
    registerViewComponents (registration);

    registry.create (registration);
    registerCallbacks();
}

static void setNavigationButtons (jam::Selector* selector)
{
    auto* registry { jam::Registry::getInstance() };
    EXPECT (registry != nullptr);

    selector->setNavigationButtons (jam::Registry::toButton (registry->make.get (Id::up)),
                                    jam::Registry::toButton (registry->make.get (Id::down)));
}

static void addAppearanceItemList (jam::Selector* selector)
{
    selector->addItemList (map::Appearance::getInstance()->get());
}

static void addUIScaleItemList (jam::Selector* selector)
{
    selector->addItemList (map::UIScaleMap::getInstance()->get());
}

static void setEncoders (jam::TextEditor* editor)
{
    jam::TerminalProcessor::setEncoders (*editor);
}

static void setDecoders (jam::ImagePreviewComponent* preview)
{
    jam::TerminalProcessor::setDecoders (*preview);
}

void EVEView::registerButtons (jam::Registry::Registration& registration)
{
    registration.buttons = [] (jam::Registry& registry)
    {
        registry.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::button));
        registry.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::up),
                                                    jam::Strings { BinaryData::getString (files::upNormal),
                                                                   BinaryData::getString (files::upOver),
                                                                   BinaryData::getString (files::upDown),
                                                                   "",
                                                                   "",
                                                                   "",
                                                                   "",
                                                                   "" });
        registry.registerComponent<jam::ButtonSVG> (jam::Strings::getView (Id::down),
                                                    jam::Strings { BinaryData::getString (files::downNormal),
                                                                   BinaryData::getString (files::downOver),
                                                                   BinaryData::getString (files::downDown),
                                                                   "",
                                                                   "",
                                                                   "",
                                                                   "",
                                                                   "" });
    };

    registration.config = [] (jam::Registry& registry)
    {
        registry.registerConfig<jam::Selector, &setNavigationButtons> (Id::selector);
    };
}

void EVEView::registerViewComponents (jam::Registry::Registration& registration)
{
    registration.components = [] (jam::Registry& registry)
    {
        registry.registerComponent<jam::Label> (jam::Strings::getView (Id::label));
        registry.registerComponent<jam::Selector> (jam::Strings::getView (Id::selector));
        registry.registerComponent<jam::TextEditor> (jam::Strings::getView (Id::textEditor));
        registry.registerComponent<jam::ImagePreviewComponent> (jam::Strings::getView (Id::imagePreviewComponent));
        registry.registerComponent<jam::TextEditor> (jam::Strings::getView (Id::markdown));

        registry.registerConfig<jam::Selector, &addAppearanceItemList> (Id::selector, jam::Identifier::toType (Id::appearance));
        registry.registerConfig<jam::Selector, &addUIScaleItemList> (Id::selector, jam::Identifier::toType (Id::UIScale));
        registry.registerConfig<jam::TextEditor, &setEncoders> (Id::textEditor);
        registry.registerConfig<jam::ImagePreviewComponent, &setDecoders> (Id::imagePreviewComponent);
    };

    registration.events = [] (jam::Registry& registry)
    {
        registry.bindEvent.add (
            Id::textEditor,
            [] (const jam::String&, jam::Component* component, jam::ViewManager::Events* chainEvents, std::string_view eventName, std::string_view)
            {
                auto* textEditor { static_cast<jam::TextEditor*> (component) };

                textEditor->bindToEvents (chainEvents->at (jam::Identifier { eventName }));
            });
    };

    registration.styles = [] (jam::Registry& registry)
    {
        registry.registerStyle<jam::StyleTerminal> (jam::Strings::getView (Id::textEditor));
        registry.registerStyle<jam::StyleMarkdown> (jam::Strings::getView (Id::markdown));
    };

    registration.makeContent = [this] (jam::Registry& registry)
    {
        registry.makeContent.add (
            Id::settings,
            [this] (const jam::String&, jam::Properties&)
            {
                return jam::ViewSettings::create (model, *jam::HtmlDocument::getOrCreate (files::settingsLayout), jam::PluginHostType {}.getHostScale());
            });
    };
}

EVEView& EVEView::getEVEView (jam::Component& component)
{
    return static_cast<EVEView&> (static_cast<Root&> (component).editor);
}

void EVEView::registerCallbacks()
{
    registry->callbacks.add (jam::String::toTag (Id::UIScale),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 getEVEView (component).resized();
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::openFile),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 getEVEView (component).openFile();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::markdown),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };
                                 const auto url { editor.getUrl() };

                                 if (url.isLocalFile())
                                     editor.getTerminalState().setProperty (Id::markdownFile, jam::String { url.getLocalFile().getFullPathName() }, nullptr);
                             });

    registry->callbacks.add (finderCommandId->get (map::FinderCommandId::dismiss),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };

                                 if (jam::PropertyConvert::toString (editor.getTerminalState().getProperty (Id::markdownFile)).isNotEmpty())
                                     editor.getTerminalState().setProperty (Id::markdownFile, jam::String {}, nullptr);
                                 else
                                     editor.commandManager->invokeDirectly (juce::StandardApplicationCommandIDs::quit, true);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomIn),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };

                                 editor.setZoom (jam::PropertyConvert::toFloat (editor.getTerminalState().getProperty (Id::zoom)) + jam::PropertyConvert::toFloat (editor.styleManager->getDefaultStyle().getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomOut),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };

                                 editor.setZoom (jam::PropertyConvert::toFloat (editor.getTerminalState().getProperty (Id::zoom)) - jam::PropertyConvert::toFloat (editor.styleManager->getDefaultStyle().getDisplayStyle (Id::zoomStep, {})));
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::zoomReset),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 getEVEView (component).setZoom (1.0f);
                             });

    registry->callbacks.add (jam::String::toTag (Id::message),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };
                                 const auto errors { jam::String { editor.model.getOrCreateComponentProperty (jam::String::toTag (Id::message), Id::value).toString() } };

                                 if (errors.isNotEmpty())
                                     editor.messageOverlay.showMessage (errors);
                             });

    registry->callbacks.add (jam::String::toTag (Id::historyCapacity),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 auto& editor { getEVEView (component) };

                                 jam::MessageBox::historyCleared (&editor);
                                 editor.clearHistory();
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::open),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 getEVEView (component).applyToTextEditors ([] (jam::TextEditor& editor)
                                 {
                                     editor.setMode (map::EditorMode::open);
                                 });
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listDown),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 static constexpr int nextEntry { 1 };
                                 setActiveGridStart (getEVEView (component).getGridStarts(), nextEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::listUp),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 static constexpr int previousEntry { -1 };
                                 setActiveGridStart (getEVEView (component).getGridStarts(), previousEntry);
                             });

    registry->callbacks.add (map::CommandId::getInstance()->get (map::CommandId::finder),
                             [] (const jam::String&, jam::Component& component)
                             {
                                 getEVEView (component).setFinderRequest ({}, jam::Strings::getView (Id::open.toString()));
                             });
}

void EVEView::initialiseView()
{
    auto& terminalProcessor { getTerminalProcessor() };
    const auto terminal { getTerminalState() };
    const auto zoom { jam::PropertyConvert::toFloat (terminal.getProperty (Id::zoom)) };
    const auto viewBounds { jam::ViewEditor::getViewBounds (model, { jam::PropertyConvert::toInt (terminal.getProperty (Id::width)), jam::PropertyConvert::toInt (terminal.getProperty (Id::height)) }, zoom) };

    view = jam::ViewEditor::create<jam::MarkdownDocument> (model, terminalProcessor.userInterfaceGetters, terminalProcessor.chainEvents, files::viewLayout, viewBounds.getWidth(), viewBounds.getHeight());
    root.addAndMakeVisible (*view);
    applyToTextEditors ([&terminalProcessor] (jam::TextEditor& editor)
    {
        editor.bindToTerminal (terminalProcessor.terminalGetters);
    });
    applyToChildren<jam::ImagePreviewComponent> (Id::imagePreviewComponent, [&terminalProcessor] (jam::ImagePreviewComponent& preview)
    {
        preview.bindToTerminal (terminalProcessor.terminalGetters);
    });
    registerOpenMode();
}

void EVEView::registerOpenMode()
{
    applyToTextEditors ([this] (jam::TextEditor& editor)
    {
        editor.setModeColour (map::EditorMode::open, jam::TextEditorStatusBar::openColourId);
        editor.registerMode (map::EditorMode::open,
                             [this] (jam::TextEditor& target, const jam::KeyPress& key)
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
                                 getGridStarts().setProperty (Id::page, jam::PropertyValue { 0 }, nullptr);
                                 setViewToList (target, getGridStarts());
                             },
                             [this] (jam::Graphics& g, const jam::TextEditor& target)
                             {
                                 paintOpenMode (g, target, getGridStarts());
                             });
    });
}

jam::Properties EVEView::getGridStarts() const
{
    return getTerminalState().getChildWithName (jam::Identifier::toType (Id::gridStarts));
}

jam::Properties EVEView::getViewDefaultKeys() const
{
    auto keys { jam::TextEditor::getDefaultKeys() };
    keys.appendChild (jam::Properties { Id::open, { { Id::value, jam::String { "o" } }, { Id::mode, Id::terminal.toString() }, { Id::layer, Id::prefix.toString() } } }, nullptr);
    keys.appendChild (jam::Properties { Id::listDown, { { Id::value, jam::String { "ctrl+shift+j" } }, { Id::mode, Id::open.toString() }, { Id::layer, jam::String {} } } }, nullptr);
    keys.appendChild (jam::Properties { Id::listUp, { { Id::value, jam::String { "ctrl+shift+k" } }, { Id::mode, Id::open.toString() }, { Id::layer, jam::String {} } } }, nullptr);
    keys.appendChild (jam::Properties { Id::defaultMode, { { Id::value, jam::String { "escape" } }, { Id::mode, Id::open.toString() }, { Id::layer, jam::String {} } } }, nullptr);

    if (jam::PluginHostType().isEND())
    {
        const jam::SharedInstance<map::TextEditorCommandId> textEditorCommandId { std::in_place };
        for (const auto command : { map::TextEditorCommandId::normal, map::TextEditorCommandId::prefix })
            keys.removeChild (keys.getChildWithName (textEditorCommandId->get (command)), nullptr);

        keys.removeChild (keys.getChildWithName (Id::open), nullptr);
    }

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
    setSize (jam::PropertyConvert::toInt (terminal.getProperty (Id::width)), jam::PropertyConvert::toInt (terminal.getProperty (Id::height)));
}

void EVEView::setZoom (float newZoom)
{
    static constexpr float minimumZoom { 0.25f };
    static constexpr float maximumZoom { 4.0f };

    getTerminalState().setProperty (Id::zoom, jam::PropertyValue { static_cast<double> (jam::clip (newZoom, minimumZoom, maximumZoom)) }, nullptr);
}

void EVEView::addCommands()
{
    const auto keysSheet { jam::Identifier::toType (Id::keys) };
    const auto config { styleManager->getDefaultStyle().getConfig (keysSheet) };
    jam::Properties keys { keysSheet };

    for (const auto& defaultKey : getViewDefaultKeys())
        if (not config.getChildWithName (jam::Identifier::toType (jam::Identifier { defaultKey.getType() })).isValid())
            keys.appendChild (defaultKey.createCopy(), nullptr);

    for (const auto& configKey : config)
        keys.appendChild (configKey.createCopy(), nullptr);

    view->applyFunctionRecursively ([this] (jam::Component* child)
    {
        commandManager->registerAllCommandsForTarget (dynamic_cast<juce::ApplicationCommandTarget*> (child));
    });

    commandManager->registerAllCommandsForTarget (this);
    commandManager->setKeyPresses (keys, *editorMode);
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
        registry->callbacks.get (name, root);

    return isPerformed;
}

EVEProcessor& EVEView::getEVEProcessor() const
{
    return static_cast<EVEProcessor&> (*getAudioProcessor());
}

EVETerminalProcessor& EVEView::getTerminalProcessor() const
{
    return getEVEProcessor().getTerminalProcessor();
}

jam::Properties EVEView::getTerminalState() const
{
    return model.getProperties().getChildWithName (jam::Identifier::toType (Id::terminal));
}

jam::Properties EVEView::getOrCreateMarkdownState() const
{
    return model.getOrCreateComponentState (jam::String::toTag (Id::markdown));
}

void EVEView::clearHistory()
{
    getTerminalProcessor().clearHistory();
}

jam::String EVEView::getOpenCommand (const juce::File& file) const
{
    const auto table { styleManager->getDefaultStyle().getConfig (jam::Identifier::toType (Id::openWith)) };
    const auto extension { file.getFileExtension() };
    const auto key { file.isDirectory() ? jam::Identifier::toType (Id::directory)
                                        : jam::Identifier::toType (jam::Identifier { jam::String { extension.isEmpty() ? file.getFileName() : extension } }) };

    return jam::PropertyConvert::toString (table.getProperty (key, table.getProperty (jam::Identifier::toType (Id::any))));
}

void EVEView::openFile()
{
    const auto url { getUrl() };

    if (url.isLocalFile())
        openFile (url.getLocalFile(), getTerminalState());
    else
        url.launchInDefaultBrowser();
}

void EVEView::openFile (const juce::File& file, const jam::Properties& terminal)
{
    const auto path { jam::String { file.getFullPathName() } };
    const auto value { getOpenCommand (file) };
    const auto* command { value.isEmpty() ? nullptr : commandManager->getCommandForName (jam::Identifier { value }) };
    const auto isBusy { jam::PropertyConvert::toBool (terminal.getProperty (Id::isRecording)) or jam::PropertyConvert::toBool (terminal.getProperty (Id::alternateScreen)) };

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
    return juce::URL { jam::PropertyConvert::toString (getTerminalState().getProperty (Id::url)).toJuceString() };
}

void EVEView::addMarkdown (const juce::File& file, bool shouldGrabFocus)
{
    static constexpr int firstFocusOrder { 1 };

    std::optional<juce::MemoryMappedFile> source;
    std::optional<std::string_view> text;

    if (file.existsAsFile())
    {
        if (file.getSize() == 0)
        {
            text = std::string_view {};
        }
        else
        {
            source.emplace (file, juce::MemoryMappedFile::readOnly);

            if (source->getData() != nullptr)
                text = std::string_view { static_cast<const char*> (source->getData()), source->getSize() };
        }
    }

    if (text.has_value())
    {
        if (auto document { jam::MarkdownDocument::parse (*text, jam::String { file.getFullPathName() }) }; document != nullptr)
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

            root.addAndMakeVisible (markdown);
            markdown->getProperties().setProperty (Id::page, true, nullptr);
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
            getTerminalState().setProperty (Id::markdownFile, jam::String {}, nullptr);
            messageOverlay.showMessage (jam::Strings::getView (jam::MarkdownDocument::isValid (*text, jam::String { file.getFullPathName() }).getErrorMessage()));
        }
    }
    else
    {
        getTerminalState().setProperty (Id::markdownFile, jam::String {}, nullptr);
        messageOverlay.showMessage (Id::failNoOpenFile + jam::String { file.getFileName() }.quoted (Chars::singleQuote));
    }
}

void EVEView::addFinder (const juce::File& directory)
{
    auto finderState { getTerminalProcessor().getModel().getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };
    finderState.setProperty (Id::directory, jam::String { directory.getFullPathName() }, nullptr);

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
    const auto finderState { getTerminalProcessor().getModel().getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };
    const juce::File directory { jam::PropertyConvert::toString (finderState.getProperty (Id::directory)).toJuceString() };

    if (finderIndex.findLine (directory) != jam::ListDocument::absentLine)
    {
        for (const auto& ephemeral : ephemerals)
        {
            if (auto* finder { dynamic_cast<jam::FinderComponent*> (ephemeral.get()) }; finder != nullptr and not finder->isShowing())
                showMenu (*finder, directory);
        }
    }
}

void EVEView::showMenu (jam::Component& finder, const juce::File& directory)
{
    static constexpr int itemResultID { 1 };
    juce::Rectangle<int> caret;
    applyToTextEditors ([&caret] (jam::TextEditor& editor)
    {
        const auto bounds { editor.getCaretBounds() };
        caret = { editor.localPointToGlobal (bounds.getTopLeft()), editor.localPointToGlobal (bounds.getBottomRight()) };
    });

    EXPECT (not caret.isEmpty());
    const auto& theme { styleManager->getDefaultStyle() };
    const auto padding { theme.getWindowStyle<int> (Id::padding) };
    const auto menuBorder { theme.getMetric<int> (Id::popupMenuBorderSize) };
    const auto itemWidth { root.getWidth() - 2 * padding - 2 * menuBorder };
    const auto screen { root.getScreenBounds() };
    const auto available { jam::findMaximum (caret.getY() - screen.getY(), screen.getBottom() - caret.getBottom()) };
    const auto height { getFinderHeight (directory, finder.getStyle(), available) };
    const auto target { screen.reduced (padding, 0).withY (caret.getY()).withHeight (caret.getHeight()) };
    juce::PopupMenu menu;
    jam::addCustomItem (menu, itemResultID, finder, itemWidth, height);
    jam::showWithOptionalCallback (menu,
                                   root,
                                   juce::PopupMenu::Options().withTargetScreenArea (target)
                                                             .withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::downwards),
                                   [this] (int)
                                   {
                                       auto finderState { getTerminalProcessor().getModel().getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };

                                       if (jam::PropertyConvert::toInt (finderState.getProperty (Id::status)) == jam::FinderComponent::runningStatus)
                                           finderState.setProperty (Id::status, jam::FinderComponent::interruptStatus, nullptr);

                                       invokeSink (finderState);
                                   });
    finder.grabKeyboardFocus();
}

void EVEView::setFinderRequest (std::string_view arguments, std::string_view sink)
{
    auto terminal { getTerminalState() };
    auto finder { getTerminalProcessor().getModel().getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::finder), nullptr) };

    terminal.setProperty (Id::finderDirectory, jam::String {}, nullptr);

    for (const auto& [ordinal, id] : finderRequest->get())
    {
        if (const auto value { jam::TerminalProcessor::getArgumentValue (arguments, id.toStringView()) }; not value.empty())
            jam::TerminalProcessor::applyToDecodedText (value, [&finder, &id = id] (std::string_view decoded) { finder.setProperty (id, jam::Strings::fromView (decoded), nullptr); });
        else
            finder.removeProperty (id, nullptr);
    }

    finder.setProperty (Id::sink, jam::String { sink }, nullptr);
    const auto requestedDirectory { jam::PropertyConvert::toString (finder.getProperty (finderRequest->get (static_cast<int> (map::FinderRequest::directory)))) };

    terminal.setProperty (Id::finderDirectory, requestedDirectory.isNotEmpty() ? requestedDirectory : jam::String { juce::URL { jam::PropertyConvert::toString (terminal.getProperty (Id::cwd)).toJuceString() }.getLocalFile().getFullPathName() }, nullptr);
}

void EVEView::invokeSink (const jam::Properties& finder)
{
    const auto sink { jam::PropertyConvert::toString (finder.getProperty (Id::sink)) };

    EXPECT (sink.isEmpty() or sinks.contains (jam::Strings::getView (sink)));

    const auto status { jam::PropertyConvert::toInt (finder.getProperty (Id::status)) };
    const auto history { jam::PropertyConvert::toString (finder.getProperty (Id::history)) };

    if (status == jam::FinderComponent::okStatus and history.isNotEmpty())
    {
        const auto isAppended { finderIndex.getHistoryFile (history).appendText (jam::String::appendNewline (jam::PropertyConvert::toString (finder.getProperty (Id::query)), {}).toJuceString(), false, false, nullptr) };
        EXPECT (isAppended);
    }

    if (sink.isEmpty())
        getTerminalProcessor().setFinderReport (status, jam::PropertyConvert::toString (finder.getProperty (Id::key)), jam::PropertyConvert::toString (finder.getProperty (Id::selection)));
    else if (status == jam::FinderComponent::okStatus and sinks.contains (jam::Strings::getView (sink)))
        sinks.get (jam::Strings::getView (sink), finder);
    getTerminalState().setProperty (Id::finderDirectory, jam::String {}, nullptr);
}

int EVEView::getFinderHeight (const juce::File& directory, const jam::StyleSheet& style, int availableHeight) const
{
    static constexpr int parentFolderRows { 1 };

    const auto cappedRows { jam::PropertyConvert::toInt (styleManager->getDefaultStyle().getDisplayStyle (Id::finderRows, {})) };
    const auto folderLine { finderIndex.findLine (directory) };
    int rows { cappedRows };

    if (folderLine != jam::ListDocument::absentLine)
    {
        int childRows { parentFolderRows };
        finderIndex.getDocuments().applyToChildren (folderLine, [&childRows] (int) { ++childRows; });
        rows = cappedRows > 0 ? jam::findMinimum (cappedRows, childRows) : childRows;
    }
    else if (cappedRows <= 0)
    {
        return availableHeight;
    }

    const auto contentHeight { jam::SearchPane::getSearchPaneHeight (style) + style.getPaneBorderSize().getTopAndBottom() + static_cast<float> (rows) * style.getMonoMetrics().cellHeight };

    return jam::findMinimum (jam::toInt (contentHeight), availableHeight);
}

void EVEView::invokeCommand (const jam::Identifier& name)
{
    if (const auto* command { commandManager->getCommandForName (name) }; command != nullptr)
    {
        applyToTextEditors ([command] (jam::TextEditor& editor)
        {
            editor.invoke (juce::ApplicationCommandTarget::InvocationInfo { command->commandID }, false);
        });
    }
}

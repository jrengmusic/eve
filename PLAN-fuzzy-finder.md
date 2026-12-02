# PLAN: FuzzyFinder

**RFC:** none. The objective comes from ARCHITECT's prompts: tracker rulings 50 to 66 (`PLAN-finder-0-tracker.md:88-106`) and the rulings of this session (R67 to R78).
**Date:** 2026-12-02
**BLESSED Compliance:** verified
**Language Constraints:** C++17 / JUCE 8.0.17 (`eve/CMakeLists.txt:139`) / JAM. One object is one translation unit (CODING.md).
**Plan file at lock:** the first action after the lock copies this plan, unchanged, to `/Users/jreng/Documents/Poems/dev/eve/PLAN-fuzzy-finder.md`. The copy replaces the file.

## Context

ARCHITECT's words, verbatim:
- R50 *"ctrl+f to open modal component at active prompt"*
- R51 *"search bar to type like fzf, from cwd recursively to deepest hierarchy"*
- R52 *"when nothing typed, empty search bar, 2 pane split act like mini finder. left side parent hiearchy file tree, right side cwd this is equivalent UI/UX like finder/explorer"*
- R53 *"default ctrl+f open finder, hjkl no navigate, i (insert mode) focus to search bar to type, result showing like fzf"*
- R54 *"at finder mode, only when left side is cwd or deeper hiearchy, right side becomes preview component (also like finder preview colum)"*
- R56 *"Pane is Viewport, menu like, dropdown (combo box?) direction could be up or down, according to active prompt position. default down."*
- R57 *"Dropdown content size to show could be set by user config, wither number (rows) to cap, or auto"*
- R58 *"auto means, when space available show maximum deepest num files currently browse at"*
- R59 *"at finder mode (file tree), shift+enter at directory is cd to that directory, at file open file (known type registered, SSOT lane with open file by clicking ls, or OPEN mode)"*
- R60 *"at fuzzy finder mode (inset, search bar not empty), left pane file list filtered, right side Preview Component exactly like fzf"*
- R62 *"must use framework API to its fullest extent"*
- R63 *"which ever component get keyboard focus, win the map, win the key"*
- R64 *"finder is always ephemeral, always at front, always want focus, always want keyboard, it's always win"*
- R65, R66 *"search bar IS fzf. eve finder IS fzf. only different on representation."*; *"both could be exactly implemented on one SSOT design"*; *"you need map? use jam::HashMap"*
- R67 (host) *"we also have our own PopupMenu wrapper, since take over chrome with glass, already cross platform. used by Selector IIRC"*; selection *"jam::PopupMenu (Recommended)"*
- R68 *"this ours, what stopping us to set not to ignore keypress?"*
- R69 *"this is gui, but inline with eve terminal, so it must be using the SSOT Style, StyleTerminal? be careful with this is logical pixel, the exact same Style used by tit for monospaced cell"*
- R70 *"what did you not understand about our Finder is fzf parity feature?"* (fzf screenshot: full width under the prompt row; list on the left half; preview on the right half)
- R71 *"FinderComponent is MatrixComponent with fixed 3 panes: 2 ROWS. Top row: 1 line TextEditor, full width (after padding top parent padding) Bottom row, 2 column: Left and right pane."*; *"Open finder default: Finder mode. focused on left pane"*; *"press `i` at Finder mode, change mode to Fuzzy, move focus to SearchBar, type, fuzzy filter the result, blank shows all (exactly like fzf)"*; *"esc (once) at Finder mode, exit Fuzzy mode, enter Finder mode again. hjkl navigate, hl to switch pane focus, enter at file open known type, enter at directory cd to that directory and close FinderCompoenent"*; *"FinderComponent left default pane, top most must also have ../ so we can always traverse above current cwd parent"*
- R72 *"correction, `enter` browse, open the path in Finder, `shift+enter` cd to selected"*; *"folder : cd"*, *"file : open file"*
- R73 *"open at home, empty?"*; *"search bar should be pinned on top, exactly like fzf"*; *"no pane outline? where should i now where am i at? look at TIT HistoryView, this is IDENTICAL"*; *"outline for focused pane, highlight selection follow focus, correct colourId, iconId"*; *"this is too wide, must be `inside` EVE bounds, with inner padding (STYLE DRIVEN from css)"*
- R74 *"you are not using jam::Model for MatrixComponent? FinderComponent is stateless? manual management state machine? not FULLY EVENT DRIVEN?"*; *"no change to jam::Model"*
- R75 *"you should not run audit before my runtime test"*
- R76 (2026-12-02, runtime test) *"GARBAGE - why only 2 lines? - why pane outline cut off? be careful not to break terminal rendering, this symptoms of gui rendering are garbage - pressing `i` hang indefinitely, after couple of min, focus goes to searchbox, but keep spinning, message thread blocked"*; *"always from LEFT to RIGHT. LEFT is PARENT, so maximum num file(s) on PARENT. RIGHT would show scrollbar automatically when the content file(s) exceeds"*. The left pane at open: ARCHITECT's selection *"cwd's contents"*. It replaces the R72 selection *"The cwd's parent folder"*.
- R77 (design) *"why using box characters at all???? THIS IS GUI COMPONENT, NOT TUI"*; *"what is setEntries? wrong semantics the component could be on demand, create and destroy. cwd file tree could be created as Document in bg, in parallel, instaneously, complete AST, parse once, memoized, cache, complete at creation, zero copy, zero alloc, zero mutation, ZERO RULES APPLIED. we probably need to re-index one level parent up, once cwd changed, so it's always recursive to childern"*; *"what can we learn from ~/Documents/Poems/dev/fzf/ ? Why we cant be faster? we can parse simd, in parallel, memoized, we never copy, it does not make any sense"*; *"jam::Array<juce::String> ??? why not using jam::Strings"*; *"why 2 lookup table? Document is the SSOT, meaning FuzzyFinder model is wrong"*
- R78 (style) ARCHITECT's selection *"StyleTerminal, by sheet (Recommended)"*, then *"it should one lane StyleCustom::drawPaneOutline only, monospaced/cell vs pixel decided by style.css if both terminal (tit, cast) not using that path, then fix it"*

### What the runtime test showed (R76), with the cause of each fault

1. **Two rows.** `getFinderRows` counted the cwd's parent (`EVEView.cpp:925-931`, `directory.getParentDirectory()`). R76 says the left pane lists the cwd, and its count sets the height.
2. **Cut outline.** `StyleTerminal::drawPaneOutline` draws box characters with `g.drawText` (`jam_StyleTerminal.cpp:179-188`). JUCE `drawText` drops the glyphs past the width (`juce_GraphicsContext.cpp:474`, `addCurtailedLineOfText`). R77 rejects box characters in a GUI component.
3. **Hang on `i`.** `ListPane::setResults` builds a `jam::Array<juce::String>` copy of every path for each walk batch. `FileTreeComponent::setEntries` makes an eager `TreeViewItem`, with shaped glyph runs, for each entry of the subtree, on the message thread, once per batch (`ListPane.h:38-45`; `jam_FileTreeComponent.cpp` `populateFolder`). JUCE `TreeView` needs every item allocated by the caller (`addSubItem`); only `ListBox` is virtual (`juce_ListBox.cpp:385-422`: row components only for the visible rows).

### The design

The FuzzyFinder is one ephemeral `jam::PopupMenu` at the active prompt row. Its one custom item is `FinderComponent`, a `jam::MatrixComponent` with three panes in two rows (R71): `SearchPane` on top; `ListPane` on the left and `PreviewPane` on the right below it.

The data is one immutable `jam::DirectoryDocument` (R77: *"Document is the SSOT"*):
- **Source.** Its source is the sorted relative paths of the cwd's parent folder and every folder below it. Each path is on one line. A folder line ends with `/`. Line 1 is the root, an empty path. The source is one `std::string` that the document adopts with no copy (`Document::addSource (std::string&&)`, `jam_Document.cpp:277-290`).
- **Lines.** `Document::addLineOffsets` indexes the lines with `jam::simd::findByte` (`jam_Document.cpp:292-300`).
- **Tree.** The sorted order makes the subtree of each folder a contiguous run of lines, because all strings with one prefix sort next to each other. A binary search over the lines gives the descendants of a folder. No second table exists (R77 *"why 2 lookup table?"*).

`DirectoryIndex` (EVE) owns the document and its `jam::Fuzzy::Finder`:
- **Walk.** When the cwd changes, it walks the cwd's parent in parallel on a thread pool (R77 *"re-index one level parent up, once cwd changed"*).
- **Publish.** It publishes the complete document, then writes the terminal row `finderRoot`.
- **Match.** The Finder matches line ranges of the document in place: no item copy, and the results are line numbers.

The panes are virtual lists: `DirectoryListComponent` is a `juce::ListBox` and `juce::ListBoxModel` in the form of `juce::FileListComponent`. It builds a row component only for each visible row, from the document lines in place (R77 *"the component could be on demand, create and destroy"*).

The pane outline is one lane: `StyleCustom::drawPaneOutline`. The `fontSize` unit of the style sheet selects cell or pixel. `em` gives the cell grid: tit and cast keep their box characters. Any other unit gives pixels: EVE draws a stroked rounded rectangle (R78).

## Overview

Done (2026-12-01 and 2026-12-02), kept:
1. Step 0: the documents agree with the code.
2. Step 1: `FileTreeComponent` keeps the caller's order, shows folder entries, and reports folder selection.
3. Step 2: `Fuzzy::Finder::readResults` returns `std::unique_ptr<ResultSet>`.
4. Step 3: the PopupMenu fork takes key presses, takes the target's LookAndFeel, and has `jam::dismissAllActiveMenus` and `jam::triggerMenuItem`.
5. Step 4: the tables: `finder` mode (37), the commands, the key rows, `finder rows`, `finderDirectory`.
6. The rejected form of 2026-12-02 left these parts. They stay:
   - the tables: `fuzzy` mode (38), `cancel`, the `pane left`/`pane right` rows, and the `matrixCommandId` member (`EVEView.h:420`, `EVEView.cpp:674-683`);
   - the pane colours and the pane padding in `style.css` (`:100-103`, `:1352-1355`);
   - the glyph-chain rows of `FileTreeComponent`, which tit uses;
   - the `ViewManager::addComponent` overload that takes a made component (`jam_ViewManager.h`, `.cpp`);
   - `EVETerminalProcessor::getModel()` (`EVETerminalProcessor.h:56`, `.cpp:40-43`);
   - `SearchPane`, `FinderComponent` (the matrix), and the EVEView `finder` callback and `finderDirectory` handler.

New:
- Step 5. Delete the walk, the tree panes, the item copy of the Finder, and the StyleTerminal pane overrides.
- Step 6. One pane lane in `StyleCustom`. The style sheet selects cell or pixel.
- Step 7. `jam::DirectoryDocument`.
- Step 8. `jam::Fuzzy::Finder` matches lines of a Document.
- Step 9. Tables: `finderRoot`, the pane corner and line metrics.
- Step 10. `DirectoryIndex`: the parallel walk, the publish, and the re-index rule.
- Step 11. `DirectoryListComponent`: the virtual list of document lines.
- Step 12. `ListPane` and `PreviewPane` on the list.
- Step 13. `FinderComponent` and EVEView: the index reaches the panes; the height counts the left pane.
- Step 14. ARCHITECT builds and tests. After the test passes: @Auditor, then the doxygen pass (R75).

## Language / Framework Constraints

- One object, one translation unit. Each new class is one header and one `.cpp`.
- The jam submodule files have no includes. Each new jam file is listed in its module header (`jam_core.h`) and its unity `.cpp` (`jam_core.cpp`), in the form of `jam_Document.h`.
- `refreshComponentForRow` returns a raw `juce::Component*`. The `ListBox` owns it and deletes it (`juce_ListBox.h:88`). The JUCE API sets that boundary. The model makes the component with `std::make_unique` and passes the ownership with `release()`.

## Framework Inventory

The rows of the first form (A1 to A40, P1 to P12, B1 to B13, Q1 to Q4) stay valid for the done steps. They are in the plan text of 2026-12-02. Only the rows below govern Steps 5 to 13.

### 1. API

| # | Need | API | Source | Step |
|---|---|---|---|---|
| C1 | Document base | `struct Document`: abstract `getToken`, `build`, `getVocabulary` | `jam_Document.h:1617-1623` | 7 |
| C2 | Document built outside the text parser | `ImageDocument`: the constructor parses; the three text hooks `jassertfalse`; `getVocabulary` returns `static const Vocabulary vocabulary { map::markupLanguage, "", "" }` | `jam_ImageDocument.h:26-74`, `.cpp:154-170` | 7 |
| C3 | Zero-copy source | `size_t addSource (std::string&& text)`: an empty source adopts the buffer, then `addLineOffsets (0)` | `jam_Document.h:1217`, `.cpp:277-290` | 7 |
| C4 | SIMD line index | `addLineOffsets`: `jam::simd::findByte` for each newline; `lineOffsets` starts with `0` | `jam_Document.cpp:292-300`; `jam_Document.h:1651-1652` | 7 |
| C5 | Line addressing (1-based) | `getByteOffset (uint32_t line, uint32_t column)`; `getLineNumber (size_t byteOffset)`; `getSource()` | `jam_Document.h:1185`, `:1234`, `:1253`; `.cpp:261-264`, `:328-344` | 7, 8 |
| C6 | Fuzzy pass | `Fuzzy::Finder` Impl: `finderChunkSize` 1024; `processChunk` calls `pattern.match (std::string_view, slab)`; the Impl holds `std::shared_ptr<const jam::Array<juce::String>> items`; `Pattern::match (std::string_view, Slab&)` | `jam_BonusMatrix.h:242`, `:379-419`; `.cpp:29-186`, `:37`, `:79` | 8 |
| C7 | Virtual list | `juce::ListBox`, `juce::ListBoxModel`: `getNumRows`, `paintListBoxItem`, `refreshComponentForRow (int, bool, Component*)`, `selectedRowsChanged`, `returnKeyPressed`; the ListBox deletes the row components | `juce_ListBox.h:57-148`; `juce_ListBox.cpp:385-422` | 11 |
| C8 | JUCE list of files | `class FileListComponent : private ListBoxModel, public ListBox`; nested `ItemComponent`; `refreshComponentForRow` updates one `ItemComponent` for each visible row | `juce_FileListComponent.h:52-99`; `.cpp:113-130`, `:262-297` | 11 |
| C9 | Icons | `StyleCustom::getIcon (int iconId)`; `StyleCustom::getFileIconId (const juce::String& fileName, bool isDirectory, bool isOpen)` | `jam_StyleCustom.cpp:185-195` | 11 |
| C10 | Glyph chain | `GlyphArrangement::getDrawRuns (...)`; `Run::paint (juce::Graphics&, juce::Colour)`; `StyleCustom::getMonoFonts()`, `getMonoMetrics()`; `AttributedString::append` | `jam_GlyphArrangement.h:266`, `.cpp:776-798`; `jam_StyleCustom.h:76`; `jam_AttributedString.h:76` | 11 |
| C11 | Cell or pixel | `StyleManager::getWidthClass (sheet)`: `fontSize` in `em` gives `AttributedChar::narrow`; `getMonoMetrics` returns unit cells for a valid narrow sheet | `jam_StyleManager.h:182-192`, `.cpp:241-248`; `jam_StyleCustom.cpp:36-52` | 6 |
| C12 | Sheet units | tit `fontSize: 1em` (`style.css:139`); cast `fontSize: 1em` (`style.css:80`); EVE `fontSize: 16` (`style.css:888`) | the three style sheets | 6 |
| C13 | Pane hooks | `PaneComponent::paint` calls `drawPaneBackground`, `drawPaneOutline`; `getContentBounds` subtracts `getPaneBorderSize()`; `PaneEdge` reads `getPaneEdgeSize`, `drawPaneEdge` | `jam_PaneComponent.cpp:34-35`, `:73`; `jam_PaneEdge.cpp:29`, `:44` | 6 |
| C14 | Pane bodies today | `StyleTerminal::drawPaneBackground`, `drawPaneOutline` (box characters, title), `getPaneEdgeSize` (2 cells), `getPaneBorderSize` (cell plus padding, `getSide` lambda); `StyleCustom` bodies empty, `getPaneEdgeSize` 8, `getPaneBorderSize` `{}` | `jam_StyleTerminal.cpp:151-227`, `.h:74-93`; `jam_StyleCustom.cpp:163-183` | 5, 6 |
| C15 | Users of the pane hooks | `TITStyle : jam::StyleTerminal` (`TITStyle.h:15`); `CastStyle : jam::StyleTerminal` (`CastStyle.h:6`); EVE registers `StyleTerminal` for `Id::textEditor` (`EVEView.cpp:497`) | the three projects | 6 |
| C16 | Stroke in a cell context | `drawRoundedRectangle` → `strokePath` → `fillPath`; `TerminalGraphicsContext::fillPath` writes half-block cells | `juce_LowLevelGraphicsContext.h:115-120`, `:150-155`; `jam_TerminalGraphicsContext.cpp:412-469` | 6 |
| C17 | Mono font | `StyleCustom::getMonoBoldFont` reads `monoFont`; `setMonoFont` sets `monoMetrics` | `jam_StyleCustom.cpp:32-35`, `:59-71` | 6 |
| C18 | Job, pool, publish | `juce::ThreadPoolJob` held by `std::unique_ptr`; `jam::SharedInstance<juce::ThreadPool> { std::in_place }`; `addJob (job, false)`; `removeJob (job, true, waitForJob)`; release, then `triggerAsyncUpdate`; `jam::Mailbox::write`/`read` | `ListPane.h:20-44`; `jam_PreviewComponent.cpp:255-259`, `:368-393`; `jam_Mailbox.h:34-53` | 10 |
| C19 | One-level listing | `juce::RangedDirectoryIterator (directory, false, "*", File::findFilesAndDirectories \| File::ignoreHiddenFiles)`; `DirectoryEntry::getFile`, `isDirectory` | `juce_RangedDirectoryIterator.h:46-62`, `:134-138` | 10 |
| C20 | Reference to a long-lived dependency | `jam::Model& model` member (`jam_OwnedComponent.h:50`); `jam::AudioModel& audioModel` member and `getPane` argument forwarding (`FinderComponent.h:24-31`, `:41`) | the two headers | 12, 13 |
| C21 | Pane leaf with a list | tit `TimelinePane : jam::PaneComponent, private juce::ListBoxModel`, member `juce::ListBox list { {}, this }` | `TimelinePane.h:14-15`, `:134` | 12 |
| C22 | Frame pull | `juce::VBlankAttachment { this, [this] (double) { ... } }` | `ListPane.h:45` | 12 |
| C23 | Model rows | `parameters.md` model table; sibling `finderDirectory` (`:69`) | `parameters.md` | 9 |
| C24 | Style metric ids | `paneComponentPadding*` (`style.md:41-44`); CSS `--PaneComponent--paddingTop` (`style.css:1352`); JUCE `drawRoundedRectangle (r, cornerSize, lineThickness)` | `jam/cast/style.md`; `eve/Source/layout/style.css`; `juce_LowLevelGraphicsContext.h:150` | 6, 9 |
| C25 | Open lane | `EVEView::openFile()` reads the `url` row; a folder takes the `directory` row of `## open with` | `EVEView.cpp:742-760` | 12 |

### 2. Pattern usage

| # | Pattern | Exemplar | Step |
|---|---|---|---|
| R1 | Document built by its constructor, text hooks assert | `ImageDocument` (C2) | 7 |
| R2 | List of files as `ListBox` plus nested `ItemComponent` | `juce::FileListComponent` (C8) | 11 |
| R3 | Pane leaf that holds a list and an `events` map | tit `TimelinePane` (C21); EVE `TreePane` `events`, `commands` (`TreePane.h:33-34`) | 12 |
| R4 | Job owned by its owner; pool removal in the destructor | `ListPane::WalkJob` (`ListPane.h:20-30`, `:43-44`) | 10 |
| R5 | Listener on Model rows with a `Function::Map` | `FinderComponent::events` (`FinderComponent.h:43`), EVEView `terminalEvents` | 10, 12 |
| R6 | Dependency passed at construction and kept as a reference | C20 | 12, 13 |

### 3. Names

| Family | Members (source) | New member (Step) |
|---|---|---|
| Document types `<Domain>Document` | `JsonDocument`, `ImageDocument`, `GitDocument` (`jam_Document` derivation list) | `DirectoryDocument` (7) |
| Document line API (1-based) | `getLineNumber`, `getByteOffset`, `getView` (`jam_Document.h:1223-1253`) | `getNumLines`, `getLine`, `getDescendants`, `findLine`, `isFolder` (7) |
| `Fuzzy::Finder` setter | `setItems`, `setPattern` (`jam_BonusMatrix.h:379-419`) | `setItems (juce::Range<int> lines, uint32_t column)` (8) |
| Result field | `RankedResult::itemIndex` | `lineNumber` (8; the field holds a document line) |
| JUCE list | `juce::FileListComponent`, `FileListComponent::ItemComponent` | `DirectoryListComponent`, `DirectoryListComponent::ItemComponent` (11) |
| List setters (write onto the view unit) | `setEntries`, `setTree` | `setFolder`, `setResults` (11) |
| Line-index type | `Document::Index` (*"Counted B-tree line index over a Document's Id::line chain"*, `jam_Document.h:494-515`) | `DirectoryIndex` (10) |
| Jobs and pools | `WalkJob`, `walkJobs` (`ListPane.h:20`, `:43`) | `WalkJob`, `walkJobs` (10; moved) |
| Terminal Model rows | `finderDirectory`, `markdownFile`, `cwd` | `finderRoot` (9) |
| Pane metrics | `--PaneComponent--paddingTop` (`style.css:1352`); JUCE `cornerSize`, `lineThickness` (C24) | `--PaneComponent--cornerSize`, `--PaneComponent--lineThickness`; ids `paneComponentCornerSize`, `paneComponentLineThickness` (6, 9) |
| `is` question on the sheet | `isFolder`, `hasKeyboardFocus` | `StyleCustom::isCellGrid()` (6; *"A sheet that sizes its `fontSize` property in `em` draws on a cell grid"*, `jam_StyleManager.h:185`) |
| Private metric reader | the `getSide` lambda (`jam_StyleTerminal.cpp:216-221`); `getMetric` (`jam_StyleCustom.cpp:308-311`) | `StyleCustom::getPaneMetric (const juce::Identifier&) const` (6; two members read it) |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| Complete at creation | the walk makes the text, the constructor parses it once; the document is const after it | `ImageDocument` |
| No copy in transit | panes and the Finder read `std::string_view` lines of the document; results are line numbers | C5, C6 |
| Published data is immutable | the last walk job releases the complete document into the Mailbox; the message thread acquires it | C18 |
| One owner (MANIFESTO B) | `DirectoryIndex` owns the document and the Finder; the Finder is destroyed before its document | Step 10 |
| 3 branches max | mode and command lookups through `jam::Function::Map` | `FinderComponent.h:42-44` |
| Consume the event payload | each pane reacts to the property it receives | `FinderComponent::valueTreePropertyChanged` |

### 5. Absence

| Need | Query | Result |
|---|---|---|
| A GUI pane outline in jam | `saw find drawPaneOutline` over `jam_style`, `jam_terminal`, `jam_gui` | only `StyleTerminal` (box characters) and the empty `StyleCustom` body. Step 6 adds the pixel form in `StyleCustom`. |
| A user of the pane hooks outside `StyleTerminal` | the same find over `tit/Source`, `cast/Source` | none; tit and cast inherit `StyleTerminal`'s bodies (C15). Step 6 moves those bodies to `StyleCustom`, so tit and cast use the one lane with no change in their code. |
| A jam directory document | the `: Document` derivation list (13 direct, 3 second level) | none. Step 7 adds it. |
| A jam readdir helper or parallel-for | earlier Pathfinder search over jam | none. Step 10 uses `juce::RangedDirectoryIterator` in pool jobs. On macOS the JUCE iterator stats each entry (`juce_Files_mac.mm:309-370`). |
| A jam `ListBox` user | earlier Pathfinder search over jam | none; tit's `TimelinePane` is the in-house user. |
| Another user of `Fuzzy::Finder` | earlier Pathfinder search over jam, tit, eve | only EVE `ListPane`; tit uses `Pattern` and `Slab` directly. Step 8 changes the Finder for its one user. |

## Validation Gate

COUNSELOR validates each step before the next one, against MANIFESTO.md (BLESSED), NAMES.md, CODING.md and this plan (no deviation, no scope drift). @Auditor runs ONCE, after ARCHITECT's runtime test passes (R75), over the whole sprint.

## Steps

### Step 5: Delete the rejected parts
**Scope:** `eve/Source/TreePane.h`, `.cpp`; `eve/Source/ListPane.h`, `.cpp`; `eve/Source/PreviewPane.h`, `.cpp`; `eve/project-info.md` (the `TreePane` source row); `jam/jam_fuzzy/finder/jam_BonusMatrix.h`, `.cpp`; `jam/jam_terminal/style/jam_StyleTerminal.h`, `.cpp`
**Action:** delete first (CAROL.md Refactor-Rewrite Discipline). The compiler errors then show what remains.
1. Delete `TreePane.h`, `TreePane.cpp` (Engineer runs `rm`) and the `TreePane` row of `project-info.md`.
2. `ListPane`: delete `WalkJob`, `waitForJob`, `setTree`, `setDirectoryEntries`, `setResults`, `getEntry`, `getEntries`, `fuzzyFinder`, `walkEntries`, `subtreeEntries`, `walkJobs`, `walk`, `vBlankAttachment` (`ListPane.h:15-45`) and their bodies. The class keeps its two constructors and its destructor; Step 12 writes its new body.
3. `PreviewPane`: delete the `TreePane` base and the folder listing (`fileTree.setEntries (ListPane::getEntries ...)`). Keep `contentStyle`, `preview`, `setPreview` and the file-to-content lookup.
4. `Fuzzy::Finder`: delete `setItems (jam::Array<juce::String>)` and the Impl member `items` (`.cpp:37`).
5. `StyleTerminal`: delete the overrides `drawPaneBackground`, `drawPaneOutline`, `getPaneEdgeSize`, `getPaneBorderSize` (`.h:74-93`, `.cpp:151-227`). Step 6 moves their bodies to `StyleCustom`.
**Validation:** `saw find` gives no symbol of the deleted code.

### Step 6: One pane lane in StyleCustom
**Scope:** `jam/jam_style/jam_StyleCustom.h`, `.cpp`
**Rule:** R78 *"it should one lane StyleCustom::drawPaneOutline only, monospaced/cell vs pixel decided by style.css"*.
**Action:**
1. `bool isCellGrid() const` holds the test of `getMonoMetrics`: `sheet.isValid() and manager.getConfig (sheet).isValid() and manager.getWidthClass (sheet) == AttributedChar::narrow` (`jam_StyleCustom.cpp:38-42`, C11). `getMonoMetrics` calls it, so the test has one source.
2. `float getPaneMetric (const juce::Identifier& metricId) const` (private): the body of the `getSide` lambda and its sheet choice (`jam_StyleTerminal.cpp:209-221`). A metric that the sheet does not hold gives `0.0f`.
3. `drawPaneBackground`: the `StyleTerminal` body (`:151-156`).
4. `drawPaneOutline`: the focus colour id as today (`:168-169`). Then one branch on `isCellGrid()`:
   - cell grid: the box-character body of `StyleTerminal` (`:160-198`), with the font `juce::Font { monoFont }.withHeight (metrics.cellHeight)` in place of `getPopupMenuFont()` (the `monoFont` form of `getMonoBoldFont`, C17). The title stays in this branch.
   - pixels: `g.drawRoundedRectangle (bounds.reduced (lineThickness * 0.5f), cornerSize, lineThickness)`, where `lineThickness` is `getPaneMetric (Id::paneComponentLineThickness)` and `cornerSize` is `getPaneMetric (Id::paneComponentCornerSize)`. The half-thickness inset is a named constant.
5. `getPaneBorderSize`: the outline width is `metrics.cellHeight` and `metrics.cellWidth` on the cell grid, and `lineThickness` in pixels. The padding of each side is `getPaneMetric (Id::paneComponentPadding*)` (`:223-226`).
6. `getPaneEdgeSize`: `paneEdgeCells` (2, `:203`) on the cell grid; `paneEdgeSize` (8, `jam_StyleCustom.cpp:171`) in pixels.
**Inventory:** C11 to C17, C24.
**Validation:**
- R78: one lane, and the style sheet decides.
- tit and cast: `fontSize: 1em` (C12), so `isCellGrid()` is true. They draw the same box characters as before, with no change in their code (C15). A stroke in a cell context would give half blocks (C16); the cell branch never strokes.
- EVE: `fontSize: 16`, so the pixel branch draws. R77 *"THIS IS GUI COMPONENT, NOT TUI"*.
- R69: the finder keeps `StyleTerminal`, the style that tit uses.

### Step 7: jam::DirectoryDocument
**Scope:** `jam/jam_core/document/jam_DirectoryDocument.h`, `.cpp` (new); `jam/jam_core/jam_core.h`, `jam_core.cpp` (one line each, after `jam_Document`)
**Action:** `struct DirectoryDocument : Document`, in the `ImageDocument` form (R1).
1. `explicit DirectoryDocument (std::string&& paths)`: `addSource (std::move (paths))` (C3), which adopts the bytes and indexes the lines (C4). `jassert` that `paths` is sorted and ends with a newline (the contract of its one producer, Step 10).
2. The source contract: one path for each line, relative to the root, sorted in byte order. A folder path ends with `/`. Line 1 is the root, an empty path.
3. `int getNumLines() const noexcept`: the lines that `lineOffsets` indexes, less the empty line after the last newline.
4. `std::string_view getLine (int lineNumber) const noexcept`: the 1-based line, with no newline, from `getByteOffset (lineNumber, 1)` to `getByteOffset (lineNumber + 1, 1) - 1` (C5).
5. `juce::Range<int> getDescendants (int lineNumber) const noexcept`: the half-open range of the lines that start with the folder path of `lineNumber`, after it. One `std::partition_point` over `[lineNumber + 1, getNumLines() + 1)` that compares the prefix. A file gives an empty range. Line 1 gives `[2, getNumLines() + 1)`.
6. `int findLine (std::string_view path) const noexcept`: one binary search; `-1` when absent.
7. `bool isFolder (int lineNumber) const noexcept`: line 1, or a line that ends with `/`.
8. `getToken`, `build`, `getVocabulary`: the `ImageDocument` bodies (C2).
**Inventory:** C1 to C5; R1; Names rows 1, 2.
**Validation:**
- R77: complete at creation; parse once; zero copy (the buffer moves); SIMD line index; one table (the base `lineOffsets`). The children of a folder are its descendants that have no further `/` before the end of the line.
- Each read is const and allocates nothing.

### Step 8: jam::Fuzzy::Finder matches lines of a Document
**Scope:** `jam/jam_fuzzy/finder/jam_BonusMatrix.h`, `.cpp`
**Action:**
1. The constructor takes the document: `Finder (const Document& document, Scheme scheme, int numThreads)`. The Impl keeps `const Document& document`; the owner destroys the Finder before the document (Step 10).
2. `void setItems (juce::Range<int> lines, uint32_t column)`: the items are the 1-based document lines in `lines`. Each item starts at byte `column` of its line (`getByteOffset (line, column)`, C5), so the root prefix of the browsed folder is not matched. It bumps the revision and starts the jobs, as `setPattern` does.
3. `processChunk` matches `pattern.match (item, slab)`, where `item` is the `std::string_view` from `column` to the end of the line, read in place (C6).
4. `RankedResult::itemIndex` becomes `lineNumber` and holds the document line.
5. An empty pattern publishes every line of the range in document order (R71 *"blank shows all"*).
**Inventory:** C5, C6; Names rows 3, 4.
**Validation:** R77 *"Document is the SSOT, meaning FuzzyFinder model is wrong"*: no item copy and no second table. The chunk size and the publish path do not change.

### Step 9: Tables
**Scope:** `eve/Source/layout/parameters.md`, `eve/cast/identifiers.md`, `jam/cast/style.md`, `eve/Source/layout/style.css`
**Action:**
1. `parameters.md`, after `finderDirectory` (`:69`), in its form: `finderRoot` | string | 1024 | | | *"Folder that the finder index covers; written when the index publishes."*
2. Identifier row `finderRoot` (`@id`, the form of `identifiers.md:98-100`).
3. `jam/cast/style.md`, after `paneComponentPadding*` (`:41-44`), in their form: `paneComponentCornerSize`, `paneComponentLineThickness`.
4. `style.css` `.metrics`, after `--PaneComponent--paddingLeft` (`:1355`): `--PaneComponent--cornerSize` and `--PaneComponent--lineThickness`, with the values of the theme's rounded outlines. COUNSELOR reads the constants of `drawTextEditorOutline` (`jam_StyleTheme.cpp:491-517`) and puts them in the delegation prompt.
5. Regenerate when ARCHITECT builds (Step 14).
**Inventory:** C23, C24; Names rows 9, 10.
**Validation:** R73 *"STYLE DRIVEN from css"*. tit and cast need no rows: their cell branch does not read the two metrics.

### Step 10: DirectoryIndex
**Scope:** `eve/Source/DirectoryIndex.h`, `.cpp` (new); `eve/project-info.md` (source row)
**Action:** `class DirectoryIndex : private juce::ValueTree::Listener, private juce::AsyncUpdater`.
1. Constructor `explicit DirectoryIndex (jam::Model& model)`: it listens to `model.state` (the terminal tree and the finder row are its children). An `events` map (R5) keyed by property:
   - `Id::cwd` (terminal tree): walk the parent of the cwd (`juce::URL { cwd }.getLocalFile().getParentDirectory()`; the `cwd` row holds a `file://` URL, `EVETerminalProcessor.cpp:200-205`, `:636-642`). R77 *"re-index one level parent up, once cwd changed"*.
   - `Id::directory` (finder row): when the folder is not `finderRoot` and not inside it (`juce::File::isAChildOf`), walk its parent. R77 *"so it's always recursive to childern"*; R71 *"so we can always traverse above current cwd parent"*.
   - The constructor walks the current cwd once, because the row exists before the listener.
2. Walk (creation, off the message thread):
   - `setRoot (const juce::File& root)` removes the running jobs (`removeJob (job, true, waitForJob)`, C18), lists `root` one level (C19), and adds one `WalkJob` for each child folder of `root`. The child files of `root` go into the first job's part.
   - `struct WalkJob : public juce::ThreadPoolJob` (R4) holds `DirectoryIndex& owner`, its folder, and its part: a `std::string` of relative paths, one for each line. It walks its folder depth-first, one level at a time (C19), and checks `shouldExit()` before each folder.
   - A finished job decrements an atomic count of the jobs (`std::atomic<int> pendingWalks`, `fetch_sub`, acquire-release). The job that brings the count to zero builds the document: it sorts the lines of all parts in byte order, writes them once into one `std::string` that starts with the root line (MANIFESTO permitted copy 4: layout conversion at creation), and makes `std::make_unique<const jam::DirectoryDocument> (std::move (text))`. It writes the document and the root into a `jam::Mailbox`, then calls `triggerAsyncUpdate()`.
3. Publish (message thread), `handleAsyncUpdate`:
   1. Read the Mailbox.
   2. Replace the Finder first: `fuzzyFinder = std::make_unique<jam::Fuzzy::Finder> (*next, jam::Fuzzy::Scheme::path, juce::SystemStats::getNumCpus())`. The old Finder ends while its document is still alive.
   3. Then `document = std::move (next)`.
   4. Then write the terminal row `finderRoot` = the root path. The panes listen to it (Step 12).
4. `const jam::DirectoryDocument& getDocument() const`, `jam::Fuzzy::Finder& getFuzzyFinder()`, `juce::File getFile (int lineNumber) const` (`finderRoot` joined with the line) and `int findLine (const juce::File& file) const` (the path relative to `finderRoot`). The panes are their callers. `getDocument` asserts a published document; a pane calls it only after a `finderRoot` that covers its folder.
5. Members, in this order: `jam::SharedInstance<juce::ThreadPool> walkJobs { std::in_place }`, the jobs (`std::vector<std::unique_ptr<WalkJob>>`), `std::atomic<int> pendingWalks`, the Mailbox, `std::unique_ptr<const jam::DirectoryDocument> document`, `std::unique_ptr<jam::Fuzzy::Finder> fuzzyFinder`, `events`. The destructor removes each job, in the form of `jam_PreviewComponent.cpp:368-372`.
**Inventory:** C18, C19; R4, R5; Names rows 7, 8.
**Validation:**
- R77: in the background, in parallel, complete at creation, parse once; the finder reads the index on each open, and never walks.
- MANIFESTO B: one owner; the Finder dies before its document.
- Published data is immutable: release by the last job, acquire on the message thread.
- `finderRoot` is the only record of the root (SSOT); no member copies it.

### Step 11: DirectoryListComponent
**Scope:** `eve/Source/DirectoryListComponent.h`, `.cpp` (new); `eve/project-info.md` (source row)
**Action:** `class DirectoryListComponent : public juce::ListBox, public juce::ApplicationCommandTarget, private juce::ListBoxModel`, in the form of `juce::FileListComponent` (R2).
1. Constructor `DirectoryListComponent (DirectoryIndex& index, juce::ValueTree finder)`: it keeps both (R6), and calls `setModel (this)` and `setRowHeight` with `getMonoMetrics().cellHeight` of its LookAndFeel (again in `lookAndFeelChanged`).
2. Rows, written as a state update of the view unit:
   - `void setFolder (int lineNumber, bool hasParentRow)`: `lines` (`jam::Array<int>`) becomes the children of the line (Step 7.5, each child then skips to the end of its descendants), after a `../` row when `hasParentRow`. `results` becomes empty.
   - `void setResults (std::unique_ptr<jam::Fuzzy::Finder::ResultSet> resultSet)`: the rows are the result lines in score order, read from the set in place. `lines` becomes empty.
   - `getNumRows`: the size of the source that holds the rows.
3. `refreshComponentForRow (int row, bool isSelected, juce::Component*)` returns a new `ItemComponent` for the row (`std::make_unique (...).release()`, C7). The ListBox deletes the old one (`juce_ListBox.h:88`).
4. `struct ItemComponent : public juce::Component` (nested, R2): it is made complete. Its constructor builds the glyph runs of the icon and the name once (C10). The icon is `getIcon (getFileIconId (name, isFolder, false))` (C9). The name is the text after the last `/` of the line; `../` for the parent row. `paint` fills the selection colour and paints the runs. The selection colour follows the focus: the focused colour ids when the list has the keyboard focus (R73 *"highlight selection follow focus, correct colourId, iconId"*). `setInterceptsMouseClicks (false, false)` keeps the ListBox selection (`juce_ListBox.h:90-93`).
5. `selectedRowsChanged`: write the finder row `path` = `index.getFile (line)` of the selected row (the parent folder for `../`).
6. Command target: `getNextCommandTarget` = `findFirstTargetParentComponent()`. Its `commands` map:
   - `treeDown` and `treeUp`: `selectRow` one row down or up.
   - `browse` (return): a folder or `../` writes the finder row `directory`; a file does what `openFile` does (R72).
   - `openFile` (shift+return): write the terminal `url` row (`juce::URL { file }.toString (false)`), then `jam::triggerMenuItem (*this)`. EVEView then runs `openFile()` (C25): a folder takes `cd`, a file opens by its `## open with` row (R59, R72).
**Inventory:** C7 to C10, C25; R2, R6; Names rows 5, 6.
**Validation:**
- R77 *"on demand, create and destroy"*: only the visible rows exist; each row is complete at creation.
- R76: a list longer than the pane shows the ListBox scrollbar.
- No path copy: an `ItemComponent` reads its line in place at creation.

### Step 12: ListPane and PreviewPane
**Scope:** `eve/Source/ListPane.h`, `.cpp`; `eve/Source/PreviewPane.h`, `.cpp`
**Action:** each pane is a `jam::PaneComponent` leaf (R3) with the two constructors of today plus `DirectoryIndex& index` (R6). It holds one `DirectoryListComponent` in `getContentBounds()`, listens to `model.state` with an `events` map, and removes the listener in its destructor. It grabs the focus for its list in `focusGained`.
1. `ListPane` (left), events:
   - `directory`, `finderRoot`, `mode` = `finder`: when `finderRoot` covers `directory`, `list.setFolder (index.findLine (directory), true)` (R71 `../` on top; R76 the left lists the cwd's contents), and select the row of `path` when `path` is in it, else the first child.
   - `mode` = `fuzzy`, or `query`: `index.getFuzzyFinder().setItems (index.getDocument().getDescendants (directoryLine), column)` once for each `directory`, where `column` is the length of the folder path plus 1; then `setPattern (query, jam::Fuzzy::CaseMode::smart, true)`.
   - A `juce::VBlankAttachment` (C22) reads `readResults()`; in `fuzzy` mode a new set goes to `list.setResults`.
2. `PreviewPane` (right), event `path`:
   - a folder: `list.setFolder (index.findLine (path), false)`; the list shows and the preview hides.
   - a file: the preview host shows the content through the existing lookup (`.md` gives the read-only `jam::TextEditor` with the markdown style; any other file gives `jam::FilePreviewComponent`); the list hides.
   - R54: the right pane is below the left selection.
**Inventory:** C20 to C22; R3, R5, R6.
**Validation:** R71, R72, R73 (the outline and the highlight follow the focus), R74 (each pane reacts to Model rows), R76 (left to right), R77 (no walk and no copy in a pane).

### Step 13: FinderComponent and EVEView
**Scope:** `eve/Source/FinderComponent.h`, `.cpp`; `eve/Source/EVEView.h`, `.cpp`
**Action:**
1. `FinderComponent (jam::Model&, jam::AudioModel&, DirectoryIndex&)` keeps `DirectoryIndex& index` beside `audioModel` (`FinderComponent.h:41`) and passes it to `ListPane` and `PreviewPane` through `getPane` (`:24-31`).
2. EVEView owns `DirectoryIndex directoryIndex { getTerminalProcessor().getModel() }`, declared before `ephemerals`, so each finder dies before the index.
3. `addFinder` passes `directoryIndex` to the `FinderComponent`.
4. Height (R76 *"maximum num file(s) on PARENT"*): the left pane rows are the children of `finderDirectory` plus the `../` row, counted from `directoryIndex.getDocument()` when `finderRoot` covers it. When the index does not cover it yet, the rows are the cap of `finder rows`, or the free space for `AUTO` (R58). The rows stop at the free space above or below the caret row. The height is the rows times the cell height, plus the search pane row and the pane borders (`getPaneBorderSize`).
5. Delete `getFinderRows` (`EVEView.cpp:925-931`, `EVEView.h:317-319`); item 4 replaces it.
**Inventory:** C20; R6.
**Validation:** R56, R57, R58, R64 (ephemeral; the index persists), R76.

### Step 14: Hand over
**Action:** ARCHITECT builds (`cast cast/spell.md --debug`) and tests. After the runtime test passes, @Auditor runs once over the sprint files, then @Pathfinder does the doxygen pass (R75).

## Acceptance (ARCHITECT builds and tests)

1. `ctrl+f` at the prompt: the glass dropdown opens under the prompt row, inside EVE's bounds with the window padding. Near the bottom of the window it opens above.
2. The panes have GUI rounded outlines from `style.css`; the focused pane has the focused colour. No box characters in EVE.
3. The left pane lists the cwd's contents with `../` on top. The height fits the left list up to the free space. The right pane shows the folder or the preview of the left selection, with a scrollbar when its list is longer.
4. `j`/`k` move in the focused pane; `h`/`l` move the focus; the highlight follows the focus. `return` goes into a folder or up from `../`; on a file it opens it. `shift+return` on a folder runs `cd`; the finder closes.
5. `i`: the search bar takes the focus at once; an empty bar lists every path below the folder; typed text shows the matches in score order. No hang at `~`. `escape` returns to Finder mode; `escape` in Finder mode closes the finder.
6. tit and cast draw their pane outlines with box characters, as before.

## BLESSED Alignment

- **Bound:** EVEView owns the index and the finder; the index owns the document, the Finder and the jobs; the Finder dies before its document; the ListBox owns its row components.
- **Lean:** one document, one list type for both panes, one pane lane for three projects.
- **Explicit:** each name, key, row and metric is a table row or a named constant.
- **SSOT:** the document is the one source of the paths; `finderRoot`, `finderDirectory` and the finder row hold the state; one test decides cell or pixel.
- **Stateless:** panes and rows read the document and the Model in place.
- **Encapsulation:** jam knows nothing of EVE; each pane does its own job on its own rows.
- **Deterministic:** the same folder gives the same sorted document and the same rows.

## Risks

1. **Byte order.** The document sorts paths in byte order (Step 7), so `Source/` lists before `assets/`. The prefix runs that `getDescendants` reads need an order that compares one byte at a time.
2. **Large roots.** At `~` the root is `/Users`. Until the first walk publishes, the panes are empty and the height is the cap or the free space (Step 13.4). The walk runs at each cwd change, so a later `ctrl+f` reads a complete index.
3. **JUCE iterator speed.** On macOS the JUCE iterator stats each entry (`juce_Files_mac.mm:309-370`). The walk is parallel at the level of the root's child folders.
4. **`cwd` form.** `SPEC.md:626` quotes ARCHITECT: *"The decoder turns the URI into the path. No reader converts a path."* The code stores the raw `file://` URI (`EVETerminalProcessor.cpp:200-205`). END is the other writer (`ENDView.cpp:191`). Step 10 reads the form that the code stores.

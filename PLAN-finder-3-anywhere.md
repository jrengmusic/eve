# PLAN: Finder Anywhere

**RFC:** none. The objective comes from ARCHITECT's prompts of this session and the rulings R50 to R78 of `PLAN-fuzzy-finder.md`.
**Date:** 2026-12-02
**BLESSED Compliance:** verified
**Language Constraints:** C++17 / JUCE 8.0.17 / JAM. One object is one translation unit (CODING.md, LANGUAGE.md:34-35).
**Plan file at lock:** the first action after the lock copies this plan, unchanged, to `/Users/jreng/Documents/Poems/dev/eve/PLAN-finder-3-anywhere.md`.

## Context

ARCHITECT's words, verbatim, this session:
- V1 (vision) *"FinderComponent, FileTreeComponent could run ANYWHERE, ANYTIME … drop fzf entirely … drop lots of nvim plugins snack picker, snack explorer, my bespoke cmake picker … nvim lua script communicate directly to EVE … ONE PATH, ONE LANE: EVE Terminal protocol"*
- V2 (index) *"only build cwd index as fast as we can"*. It replaces R77 *"re-index one level parent up, once cwd changed"*.
- V3 (platforms) *"must be crossplatform"*; *"so we roll our own to replace juce slow path? jam::RangedDirectoryIterator?"*
- V4 (building blocks) *"we already have all the building blocks to parse any document as fast we can with simd, thread pool, how?"*
- V5 (scope, selection) *"+ protocol + tmux cell CLI"*
- V6 (cache, selection) *"Disk index in ~/.cache/eve"*
- V7 (index is generic) *"must not hardcode, what is `index`, index is index, could be anything cli request to build whatever it being used as query. like for example for nvim to replace picker/explorer. you follow?"*
- V8 (form) *"ISOMORPHIC ABSTRACTION"* to fzf.vim (`~/Documents/Poems/dev/fzf.vim/`, on `~/Documents/Poems/dev/fzf/plugin/fzf.vim`)
- SPEC.md:709-710 *"reminder reference only to learn isomorphic, logic business, never byte-to-byte translate"*
- SPEC.md:216-218 *"this is our open seam to transport, communicate, open API via shell scripting hence, any CLI … can use the exact consistent ONE path protocol"*

The rulings R50 to R78 stay in force, except where V2 replaces R77 (index root).

### State of the code at plan time (read this session)

Steps 5 to 13 of `PLAN-fuzzy-finder.md` are in the code:
- `jam::DirectoryDocument` (`jam_DirectoryDocument.h:7-47`), `Fuzzy::Finder (const Document&, Scheme, int)` with `setItems (juce::Range<int>, uint32_t)` (`jam_BonusMatrix.h:397-409`).
- EVE `DirectoryIndex` (`DirectoryIndex.h:5-60`), `DirectoryListComponent` (`.h:6-75`), `ListPane`, `PreviewPane`, `SearchPane`, `FinderComponent` (whole files read).
- The one pane lane in `StyleCustom` (`jam_StyleCustom.cpp:186-295`) and the pane metrics in CSS (`style.css:1352-1357`).

### Faults still open (cause, read this session)

1. **Message thread blocks.** `DirectoryIndex::walkJobs` (`DirectoryIndex.h:53`) and `ImagePreviewComponent::decodeJobs` (`jam_ImagePreviewComponent.h:525`) are both `jam::SharedInstance<juce::ThreadPool>`. `SharedInstance::create` joins the live object of its type when one exists (`jam_SharedInstance.h:40-59`). So a walk of a large root fills the pool that image decode uses. `ImagePreviewComponent::getImage` waits on the message thread in a loop until its job ends (`jam_ImagePreviewComponent.cpp:331-335`).
2. **Walk speed.** The walk uses `juce::RangedDirectoryIterator` (`DirectoryIndex.cpp:104`, `:125`). JUCE stats each entry on macOS and Linux (`juce_Files_mac.mm:309-370`, `juce_CommonFile_linux.cpp:109-124`). The jobs are one for each child of the root (`DirectoryIndex.cpp:123-126`), so one deep child runs on one thread.
3. **Pane metrics read 0.** `getPaneMetric` reads `sheet` when it is valid (`jam_StyleCustom.cpp:288`). The finder style is the `textEditor` sheet (`EVEView.cpp:875`, `:497`). The pane rows are in the global `.metrics` block (`style.css:887`, `:1352-1357`). The siblings `getScrollBarContentGap` and `getDefaultScrollbarWidth` read the global sheet (`jam_StyleCustom.cpp:325-328`, `:432-434`).
4. **Grey list background.** No style row sets `juce::ListBox::backgroundColourId`. The JUCE V4 default is `widgetBackground` (`juce_LookAndFeel_V4.cpp:1405`). The ListBox paints it (`juce_ListBox.cpp:614`).
5. **Preview parse on the message thread.** `PreviewPane::getContent` parses Markdown synchronously (`PreviewPane.cpp:103-111`), called from `setPreview` (`:81`) in the `path` event (`:30`).

## Overview

The finder becomes an fzf-isomorphic component in a new jam module, `jam_finder`. Two hosts use one source:
1. EVE (GUI, `jam::PopupMenu` at the prompt).
2. A request on the EVE terminal protocol, from any client in an EVE terminal. The selection returns as a reply on the same lane.
3. [REMOVED 2026-12-03] A console CLI in the tit form. ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."* Under tmux, the `eve finder` client reaches EVE through the tmux passthrough (`Source/shell/eve:50-51`).

The index is any list of lines. The default source is the walk of the cwd. A new `jam::RangedDirectoryIterator` does the walk with no stat for each entry, on a pool that the index owns. A copy of the complete index is on disk in `~/.cache/eve`.

## Language / Framework Constraints

- One object, one translation unit. Templates and `constexpr` stay in headers.
- jam submodule files include nothing. A native file includes only its platform headers (CODING.md HEADER DISCIPLINE). Each new jam file is listed in its module header and its unity `.cpp`.
- `CMakeLists.txt` is generated from `project-info.md` (EVE CLAUDE.md Build 1). Module rows go into `project-info.md`.

## Framework Inventory

### 1. API

| # | Need | API | Source | Step |
|---|---|---|---|---|
| A1 | Iterator family | `juce::RangedDirectoryIterator`: `value_type = DirectoryEntry`, input iterator, default ctor is the end, `std::shared_ptr<DirectoryIterator> iterator` member, free `begin`/`end` | `juce_RangedDirectoryIterator.h:110-195` | 1 |
| A2 | Entry family | `juce::DirectoryEntry`: `getFile`, `isDirectory`, `isHidden` | `juce_RangedDirectoryIterator.h:46-86` | 1 |
| A3 | Native file per OS, guard inside | `jam_ByteFIFO_mac.cpp:1` `#if JUCE_MAC`; `_windows.cpp:1` `#if JUCE_WINDOWS`; unity includes both with no `#if` (`jam_core.cpp:10-12`) | jam_core | 1 |
| A4 | POSIX native file | `jam_TerminalDisplay_posix.cpp:1` `#if JUCE_MAC \|\| JUCE_LINUX` | jam_terminal | 1 |
| A5 | Opaque native state | `struct Native; std::unique_ptr<Native> native;` | `jam_ChildProcess.h:119-122` | 1 |
| A6 | Zero-copy source | `Document::addSource (std::string&&)`: an empty arena adopts the buffer, then `addLineOffsets (0)` | `jam_Document.cpp:277-290` | 2 |
| A7 | SIMD line index | `addLineOffsets` with `jam::simd::findByte` | `jam_Document.cpp:292-299` | 2 |
| A8 | Line reads | `DirectoryDocument::getNumLines`, `getLine`, `getLineAt`; constants `absentLine`, `rootLine`, `firstColumn` | `jam_DirectoryDocument.h:11-19`, `.cpp:13-20`, `:77-79` | 2 |
| A9 | Get-or-create folder | `jam::File::getOrCreateDirectory (parent, child)`; `getUserApplicationDataDirectory (productOrCompanyName)` | `jam_File.h:32-33`, `:220`; `jam_File.cpp:262-279` | 3 |
| A10 | Cache root | `juce::File::userHomeDirectory`; `windowsLocalAppData` (*"%LOCALAPPDATA%"*) | `juce_File.h:886`, `:993-994` | 3 |
| A11 | Cache sibling | `CAROLINEModel::getCacheDirectory`: `#if JUCE_WINDOWS … #else userHomeDirectory/.cache/<name>` | `CAROLINEModel.cpp:42-49`; `files::cacheDirectory` = `".cache"` (`caroline/Source/generated/Generated.cpp:133`) | 3 |
| A12 | Identifier row | `| @id | downloads | \`Downloads\` | Downloads directory label. |` | `jam/cast/core.md:88` | 3 |
| A13 | Cell display | `TerminalUnixDisplay`: input is stdin when it is a terminal, else `/dev/tty`; `write` and `getWinsize` use `STDOUT_FILENO`; `open` needs `isatty (STDOUT_FILENO)` | `jam_TerminalDisplay_posix.cpp:8`, `:21`, `:70-82` | 4 |
| A14 | Window gate | `initialise`: `shouldRunWindow (arguments) and isTerminalInput() and isTerminalOutput()`; else `setApplicationReturnValue (runCommandLine (arguments))`, `quit()`; base `shouldRunWindow` is `arguments.isEmpty()` | `jam_TerminalApp.cpp:24-27`, `:55-74` | 4, 12 |
| A15 | Module command map | `## MatrixCommandId` table (`name`, `key`, `value`); member `jam::SharedInstance<map::MatrixCommandId> matrixCommandId { std::in_place }`; `CommandManager::addCommands`, `setInfo` | `jam/cast/gui.md:271-288`; `jam_MatrixComponent.h:382`, `.cpp:369-374` | 5 |
| A16 | Module dependencies | `jam_gui`: no `jam_fuzzy`; `jam_fuzzy`: `jam_core`; `jam_markdown_graphics`: `… jam_gui jam_markdown …`; `jam_tui`: `… jam_markdown_graphics jam_gui jam_terminal`; `jam_subprocess`: `jam_core juce_core juce_events` | `jam_gui.h:9`, `jam_fuzzy.h:9`, `jam_markdown_graphics.h:9`, `jam_tui.h:9`, `jam_subprocess.h:9` | 5 |
| A17 | Module code-gen index | `## index` rows `@jam_<Module>` → `../generated/jam_<Module>.h` and `@jam_<Module>Source` → `.cpp` | `jam/cast/spell.md:11-40` | 5 |
| A18 | Own pool | `juce::ThreadPool (const Options&)`; `ThreadPoolOptions::withThreadName`, `withNumberOfThreads`; `addJob (std::function<void()>)`; `removeAllJobs (bool interruptRunningJobs, int timeOutMilliseconds, JobSelector* = nullptr)` | `juce_ThreadPool.h:166-198`, `:223`, `:301`, `:335-337` | 6, 7 |
| A19 | Publish | `jam::Mailbox<T>::write`, `read` | `jam_Mailbox.h:41-53` | 6, 7 |
| A20 | Command source | `jam::ChildProcess::start (const jam::Strings&, const juce::File& workingDirectory)`, `readProcessOutput`, `waitForProcessToFinish`, `getExitCode`, `kill`; `getArguments (std::string_view)` | `jam_ChildProcess.h:44-116` | 6 |
| A21 | Disk write | `juce::TemporaryFile (const File& targetFile)`, `overwriteTargetFileWithTemporary()` | `juce_TemporaryFile.h:124`, `:185` | 6 |
| A22 | Disk read | `juce::MemoryMappedFile (const File&, AccessMode, bool exclusive = false)`, `getData`, `getSize` | `juce_MemoryMappedFile.h:72`, `:101-106` | 6 |
| A23 | Async job and publish | `ImagePreviewComponent::DecodeJob : juce::ThreadPoolJob`; `handleAsyncUpdate` reads the published frames | `jam_ImagePreviewComponent.h:166`; `.cpp:134`, `:389-394` | 7 |
| A24 | Global sheet metric | `StyleManager::getInstance()->getConfig (StyleManager::getStyleSheet())` | `jam_StyleCustom.cpp:325-328`, `:432-434` | 7 |
| A25 | EVE operations | `eveMarker`, `nameKey`, `pathKey`; `commandOperation`, `previewOperation`; `eveOperations` HashMap; `eveConstruction` array sized `map::EveOperation::preview + 1`; `getArgumentValue`; `applyToDecodedText` | `jam_TerminalProcessor.h:188-191`, `:297-298`, `:147`; `.cpp:1233-1253`, `:1267-1278`, `:1355-1375`; enum `jam/cast/terminal.md:1259-1265` | 9 |
| A26 | Event lane with count | `events.add<const char*, int> (Id::command, …)`: payload into `commands` FIFO, `numCommands` row + 1 | `EVETerminalProcessor.cpp:180-198`; drain `:276-298`; listener `EVEView.cpp:295-298` | 9 |
| A27 | Bytes to the shell | `EVETerminalProcessor::addInput (const char*, int)` from the message thread | `EVETerminalProcessor.cpp:401-413`; caller `setOpenCommand` `:436-444` | 9 |
| A28 | Base64 into a stream | `juce::Base64::convertToBase64 (OutputStream&, const void*, size_t)` | `juce_Base64.h:50` | 9 |
| A29 | Client | `eve()` with `command`, `preview`; `_eve_encode` | `Source/shell/eve:4-41`; PowerShell `powershell_integration.ps1:44-55` | 10 |
| A30 | nvim reply read | `vim.tty.request (payload, opts, on_response)` over `TermResponse`; `nvim_ui_send` | `neovim/runtime/lua/vim/tty.lua:3-20`; `osc52.lua:21-32` | 10 |
| A31 | tmux drops OSC 1337 | no `case 1337` (`input.c:2922-2977`); passthrough needs `allow-passthrough`, default 0 (`input.c:2873-2875`, `options-table.c:1414`) | tmux | 10, 12 |
| A32 | Cell host | `Application : jam::TerminalApp`; `createProcessor`, `runCommandLine`; `jam::TerminalAppProcessor`; `juce_add_console_app` | `tit/Source/Main.cpp:111-130`; `TITProcessor.h:20-21`; `tit/project-info.md:48`, `:122-138`, `:227` | 12 |
| A33 | Exit status | fzf: `0` normal, `1` no match, `130` interrupted with CTRL-C or ESC | `fzf/man/man1/fzf.1:1455-1466` | 8, 12 |
| A34 | fzf walker defaults | `WalkerOpts{file: true, hidden: true, follow: true}`; skip `.git`, `node_modules` | `fzf/src/options.go:811-813` | 6 |
| A35 | fzf source order | input channel; else the command; else, when stdin is a terminal, `FZF_DEFAULT_COMMAND` or the walker; else stdin | `fzf/src/reader.go:133-149` | 12 |

### 2. Pattern usage

| # | Pattern | Exemplar | Step |
|---|---|---|---|
| P1 | One header, native halves guarded inside, unity includes all | `jam_ByteFIFO` (A3) | 1 |
| P2 | Range-for iterator with shared native state | `juce::RangedDirectoryIterator` (A1) | 1 |
| P3 | Document built by its constructor, text hooks assert | `ImageDocument` (`jam_ImageDocument.h:26-74`) and `DirectoryDocument` | 2 |
| P4 | Module command map in the module vocabulary | `MatrixCommandId` (A15) | 5 |
| P5 | Model row listener with a `Function::Map` of events | `ListPane::events` (`ListPane.cpp:27-30`), `DirectoryIndex::events` (`DirectoryIndex.cpp:8-31`) | 5, 6, 8 |
| P6 | Job, pool, Mailbox, `triggerAsyncUpdate` | `DirectoryIndex::setDocument` (`DirectoryIndex.cpp:134-154`), `handleAsyncUpdate` (`:200-208`) | 6, 7 |
| P7 | Terminal event, FIFO, count row, drain on the message thread | `command` (A26) | 9 |
| P8 | Report written as bytes on the terminal lane | `setBackgroundReport` (`jam_TerminalProcessor.cpp:480-508`) | 9 |
| P9 | Console app on `jam::TerminalApp` | tit (A32) | 12 |

### 3. Names

| Family | Members (source) | New member (Step) |
|---|---|---|
| JUCE iterator | `juce::RangedDirectoryIterator`, `juce::DirectoryEntry` (A1, A2); jam mirrors JUCE names: `jam::File`, `jam::Array` | `jam::RangedDirectoryIterator`, `jam::DirectoryEntry` (1). ARCHITECT named the first (V3). |
| Entry readers | `getFile`, `isDirectory`, `isHidden` (A2) | `getName`, `isDirectory`, `isHidden`, `isSymbolicLink` (1) |
| `<Domain>Document` | `JsonDocument`, `XmlDocument`, `ImageDocument`, `DirectoryDocument` (the `: Document` list read this session) | `ListDocument` (2): one item on each line, the fzf input list |
| `jam::File` folders | `getUserApplicationDataDirectory`, `getCommonApplicationDataDirectory`, `getDownloadsDirectory` (`jam_File.h:199-247`) | `getUserCacheDirectory (const juce::String& productOrCompanyName)` (3) |
| core ids (labels) | `applicationSupport`, `downloads` (`core.md:43`, `:88`) | `cache` = `.cache` (3) |
| jam modules by domain | `jam_fuzzy`, `jam_terminal`, `jam_markdown` | `jam_finder` (5); SPEC Feature 4 *"Finder Layer"* |
| Module command maps | `MatrixCommandId`, `TextEditorCommandId` (`gui.md:271`; `jam_TextEditor.cpp:236`) | `FinderCommandId` (5) |
| `*Index` | `Document::Index`, EVE `DirectoryIndex` | `jam::FinderIndex` (5, 6): the index that the finder searches. `DirectoryIndex` is deleted; it names one source of many (V7). |
| Jobs and pools | `WalkJob`, `walkJobs` (`DirectoryIndex.h:24`, `:53`); `DecodeJob`, `decodeJobs` | `WalkJob`, `SourceJob`, `indexJobs` (6); `ParseJob` (7) |
| EVE operation words and keys | `command`, `preview`; `nameKey`, `pathKey` (A25) | `finder`; `sourceKey`, `directoryKey` (`dir`), `queryKey`, `expectKey`, `multiKey`, `historyKey`, `sinkKey`, `schemeKey`, `walkerKey`, `walkerSkipKey` (9). The key words are fzf's spec words (V8). |
| Count rows | `numCommands`, `numGridEvents`, `numPrompts` (`parameters.md:45-49`) | `numFinderRequests` (9) |
| Finder rows | `finderDirectory`, `finderRoot`, `finderRows` | finder tree rows `source`, `expect`, `multi`, `history`, `sink`, `scheme`, `key`, `selection`, `status` (8) |
| Reports | `setModeReport`, `setBackgroundReport`, `writeReply` (A25, P8) | `setFinderReport` (9) |
| Mode return | `defaultMode` row: *"Text editor mode that a return from a modal state enters"* (`parameters.md:105`) | finder tree `defaultMode` (8) |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "Uniform signature in the type" | `jam::Function::Map<juce::Identifier, jam::Function::pointerCapacity, void (juce::ValueTree&)> events` | `ListPane.h:42` |
| "No `==` / `!=` on strings" | operation words through `jam::HashMap<std::string_view, int>` | `jam_TerminalProcessor.cpp:1249-1253` |
| "Consume the event payload" | each event lambda reacts to its property | `ListPane.cpp:27-30` |
| Complete at creation | the last job builds the whole text, the document adopts it | `DirectoryIndex.cpp:134-154` |
| Published data is immutable | Mailbox write by the producer, read on the message thread | `DirectoryIndex.cpp:152`, `:202` |
| Deadline thread | not touched. The walk, the parse and the request run off the audio thread and the terminal clock thread. The decoder slot only fires one event (A25). | `jam_TerminalProcessor.cpp:1358-1364` |
| Permitted copy 1 (OS boundary) | `readdir` names; `FindNextFileW` names, converted once; the cache file read; the child process output | MANIFESTO E |

### 5. Absence

| Need | Query | Result |
|---|---|---|
| A jam directory iterator | ling `workspaceSymbol "RangedDirectoryIterator"` | `[]` (index Pathfinder) |
| A jam cache folder | ling `workspaceSymbol "getCacheDirectory"`; `saw find -r "Cache\|cache" jam_File.h` | `[]`; no match |
| A jam line-list Document | `saw find -r "(struct\|class) \w+ *: *(public +)?(jam::)?Document\b"` over jam and tit | 15 Document types, none for a plain list |
| A finder reply writer in EVE | `saw find "reply\|Reply\|Report"` over `EVETerminalProcessor.h`, `EVEView.cpp`, `FinderComponent.cpp`, `DirectoryIndex.cpp` | none (protocol Pathfinder) |
| OSC 1337 in tmux | `saw find "1337" tmux/input.c tmux/tty-keys.c` | none |
| A module above `jam_gui` and `jam_fuzzy` | the dependency lines (A16) | none |

## Validation Gate

CONDUCTOR validates each step before the next one, against MANIFESTO.md (BLESSED), NAMES.md, CODING.md and this plan (no deviation, no scope drift). @Auditor runs once, after ARCHITECT's runtime report (R75).

## Steps

### Step 1: jam::RangedDirectoryIterator
**Scope:** `jam/jam_core/file/jam_RangedDirectoryIterator.h`, `.cpp`; `jam/jam_core/file/native/jam_RangedDirectoryIterator_posix.cpp`, `_windows.cpp`; `jam_core.h`, `jam_core.cpp` (the list lines).
**Action:**
1. `class DirectoryEntry` (A2 family) is the value of the iterator. Members: `std::string_view getName() const noexcept`, `bool isDirectory() const noexcept`, `bool isHidden() const noexcept`, `bool isSymbolicLink() const noexcept`. The name view stays valid until the next increment.
2. `class RangedDirectoryIterator` takes the form of A1:
   - `using value_type = DirectoryEntry`; `iterator_category = std::input_iterator_tag`.
   - The default constructor is the end. `explicit RangedDirectoryIterator (const juce::File& directory)`.
   - `operator==` is true when both are at the end. `operator*`, `operator->`, pre-increment. Free `begin`, `end`.
   - One folder, no recursion, no pattern.
   - The native state is `std::shared_ptr<Native>`, because A1 holds a `shared_ptr` and `begin (const&)` copies. `struct Native` is declared in the header (A5).
3. POSIX native (`#if JUCE_MAC || JUCE_LINUX`, A4):
   1. `opendir`, `readdir`. Skip `.` and `..`.
   2. The type is `d_type`. `DT_UNKNOWN` takes one `fstatat (dirfd, name, AT_SYMLINK_NOFOLLOW)`.
   3. `DT_LNK` gives `isSymbolicLink`. One `fstatat` with no flag gives `isDirectory` of the target.
   4. `isHidden` is a leading `.`. The name is the `d_name` bytes, unchanged.
4. Windows native (`#if JUCE_WINDOWS`, A3):
   1. `FindFirstFileExW (L"\\\\?\\" + path + L"\\*", FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH)`, then `FindNextFileW`.
   2. `FILE_ATTRIBUTE_DIRECTORY`, `FILE_ATTRIBUTE_HIDDEN`. A link is `FILE_ATTRIBUTE_REPARSE_POINT` with `dwReserved0 == IO_REPARSE_TAG_SYMLINK`.
   3. The name converts once with `WideCharToMultiByte (CP_UTF8, …)` into a buffer of `Native`, sized at construction for the longest name.
**Inventory:** A1-A5; P1, P2; Names rows 1, 2.
**Validation:**
- V3: one lowest-level path on each OS. No stat for each entry where the OS gives the type.
- No allocation for each entry (MANIFESTO E, transit).

### Step 2: jam::ListDocument
**Scope:** `jam/jam_core/document/jam_ListDocument.h`, `.cpp` (new); `jam_DirectoryDocument.h`, `.cpp`; `jam_core.h`, `jam_core.cpp`.
**Action:**
1. `struct ListDocument : Document`. `explicit ListDocument (std::string&& lines)` adopts the text (A6). It asserts that the text starts and ends with a newline.
2. Line `rootLine` (1) is empty. The items are lines 2 to `getNumLines()`.
3. These move here from `DirectoryDocument` (A8): the constants `absentLine`, `rootLine`, `firstColumn`, and `getNumLines`, `getLine`, `getLineAt`, `getToken`, `build`, `getVocabulary`.
4. `virtual juce::Range<int> getDescendants (int lineNumber) const noexcept`: `rootLine` gives every item; any other line gives an empty range.
5. `virtual bool isFolder (int lineNumber) const noexcept`: true only for `rootLine`.
6. `struct DirectoryDocument : ListDocument` keeps its sort assert. It overrides `getDescendants` and `isFolder` with its bodies of today. It keeps `findLine` and `applyToChildren`.
**Inventory:** A6-A8; P3; Names row 3.
**Validation:** V7: a list from any source is a Document that `Fuzzy::Finder` matches in place (`Finder (const Document&, …)`, `jam_BonusMatrix.h:397`). One line table for both types (S).

### Step 3: Cache folder
**Scope:** `jam/jam_core/file/jam_File.h`, `.cpp`; `jam/cast/core.md`.
**Action:**
1. `core.md`, in the form of A12: `| @id | cache | \`.cache\` | User cache directory label. |`.
2. `static juce::File getUserCacheDirectory (const juce::String& productOrCompanyName)`:
   - Windows: the parent is `windowsLocalAppData`.
   - Else: the parent is `userHomeDirectory` child `Id::cache` (A10, A11).
   - Then `getOrCreateDirectory (parent, productOrCompanyName)` (A9).
**Inventory:** A9-A12; Names rows 4, 5.
**Validation:** V6 *"~/.cache/eve"*. On Windows the root is the one that cast uses for its cache (EVE CLAUDE.md Build 5, `%LOCALAPPDATA%/cast`).

### Step 4: Cell display on the controlling terminal
**Scope:** `jam/jam_terminal/display/native/jam_TerminalDisplay_posix.h`, `.cpp`; `jam_TerminalDisplay_windows.h`, `.cpp`; `jam/jam_tui/app/jam_TerminalApp.cpp`.
**Action:**
1. POSIX: add `const int output`. It is `STDOUT_FILENO` when stdout is a terminal, else `::open ("/dev/tty", O_WRONLY | O_CLOEXEC)`. This mirrors `input` (A13). `write`, `getWinsize` and the `open` test use `output`. The destructor closes `output` when it is not stdout.
2. Windows: the same rule with `CONOUT$`. CONDUCTOR reads `jam_TerminalDisplay_windows.h/.cpp` before this delegation and pastes the input rule of that file into the prompt.
3. `TerminalApp`: the terminal test moves into the base `shouldRunWindow`: `arguments.isEmpty() and isTerminalInput() and isTerminalOutput()`. `initialise` tests `shouldRunWindow (arguments)` only. tit does not override `shouldRunWindow` (`tit/Source/Main.cpp:111-145`), so tit keeps its behaviour.
**Inventory:** A13, A14.
**Validation:** the fzf form: the UI goes to the terminal, the result goes to stdout (`sel=$(finder)`). tit: the same gate as before.

### Step 5: Module jam_finder (move, then delete)
**Scope:**
- new `jam/jam_finder/` (`jam_finder.h`, `jam_finder.cpp`, `finder/`);
- `jam/cast/finder.md` (new); `jam/cast/spell.md` (the `## index` rows, A17);
- moved from `eve/Source`: `FinderComponent`, `SearchPane`, `ListPane`, `PreviewPane`, `DirectoryListComponent`, `DirectoryIndex` (becomes `FinderIndex`);
- `eve/project-info.md`: the source rows out; the `@user-module` rows `jam_finder` and `jam_subprocess` in;
- `eve/cast/identifiers.md` and the EVE key-command table: the rows that move.
**Action:**
1. Module header: `dependencies: juce_gui_basics jam_core jam_gui jam_fuzzy jam_markdown jam_markdown_graphics jam_style jam_subprocess` (A16). No cycle: no listed module depends on a finder.
2. Move each file into `jam_finder/finder/` as `jam_<Name>.h/.cpp`, in namespace `jam`. Engineer runs `rm` on the EVE files (delete first, CAROL.md Refactor-Rewrite).
3. `jam/cast/finder.md` holds:
   - the identifiers that the moved files name and that EVE defines today (`finder`, `query`, `directory`, `finderRoot`, `search`, `parent`, `images`, and the other `Id::` names that the moved files use);
   - `## FinderCommandId` in the form of A15, with the commands `search`, `cancel`, `dismiss`, `treeDown`, `treeUp`, `browse`, `openFile`, `toggle`.
   The EVE rows of the same names are deleted (S). The key sheet rows keep their command names.
4. `jam/cast/spell.md`: the `@jam_Finder` and `@jam_FinderSource` rows in the form of A17. CONDUCTOR reads the rows that use each alias and pastes their form into the prompt.
5. `FinderComponent` and `DirectoryListComponent` hold `jam::SharedInstance<map::FinderCommandId>` in place of `map::CommandId` (A15).
6. `FinderComponent` takes `jam::Model&`, `jam::FinderIndex&`, and the preview style (`juce::LookAndFeel&`) in place of `jam::AudioModel&`. `PreviewPane` takes the style. EVE passes the `markdown` style that it builds today (`PreviewPane.cpp:24`).
7. `jam::dismissAllActiveMenus` and `jam::triggerMenuItem` leave the components. Closing is a Model row (Step 8).
**Inventory:** A15-A17; P4; Names rows 6, 7, 8.
**Validation:** V1 *"could run ANYWHERE"*: no EVE type in `jam_finder` (`saw find "EVE\|AudioModel\|Registry" jam_finder` gives none). The compiler errors in EVE show every remaining use.

### Step 6: FinderIndex
**Scope:** `jam/jam_finder/finder/jam_FinderIndex.h`, `.cpp`.
**Action:**
1. Ownership. `juce::ThreadPool indexJobs { juce::ThreadPoolOptions{}.withThreadName (…).withNumberOfThreads (juce::SystemStats::getNumCpus()) }` is a member, not a `SharedInstance` (fault 1). The destructor calls `indexJobs.removeAllJobs (true, waitForJob)` before the members die.
2. Sources, a `Function::Map` keyed by the source type (V7):
   - **walk** (no `source` row):
     1. The root is the `dir` row, else the cwd (V2).
     2. Stop the running jobs: `removeAllJobs (true, waitForJob)`.
     3. One `WalkJob` for each folder. It lists its folder with `jam::RangedDirectoryIterator` (Step 1). It appends each kept path to its own `std::string`: relative to the root, a folder ends with `/`. It adds one job for each child folder (fault 2).
     4. An atomic count holds the open jobs. The job that brings it to 0 moves every part, under a `juce::CriticalSection`, into the sorted text (`getSortedLines`, `setDocument` of today). It builds `jam::DirectoryDocument`.
     5. Walker rules come from the `walker` and `walkerSkip` rows, with the defaults of fzf (A34): files on, hidden on, follow on; skip `.git` and `node_modules`.
     6. The walk follows a link only when its target is not the folder or one of its ancestors (`juce::File::isAChildOf`).
   - **command** (`source` row):
     1. One `SourceJob` runs `jam::ChildProcess::start (ChildProcess::getArguments (source), dir)` (A20).
     2. It reads the output to the end into one `std::string` that starts with a newline (permitted copy 1).
     3. It adds a final newline when the output has none. It builds `jam::ListDocument`.
3. Publish (P6): Mailbox, then `triggerAsyncUpdate`. On the message thread:
   1. Replace the `Fuzzy::Finder` first.
   2. Then replace the document.
   3. Then write `finderRoot` (`DirectoryIndex.cpp:200-208`).
   The scheme is the `scheme` row. Without it, the scheme is `path` for the walk and `standard` for a command (`Scheme`, `jam_BonusMatrix.h:87-92`).
4. Disk copy of the walk (V6):
   1. The file is `getUserCacheDirectory (cacheName)` child `index`, child the hex of `root.getFullPathName().hashCode64()`.
   2. The last walk job writes the complete text with `juce::TemporaryFile` and `overwriteTargetFileWithTemporary` (A21). A reader sees an old file or a new file, never a part.
   3. At a walk start, when the file exists, a job maps it (A22), copies it once into a `std::string`, and publishes it at once. The walk then replaces it whole.
   4. `cacheName` is a constructor argument. Both hosts pass `eve`.
**Inventory:** A18-A22, A34; P5, P6; Names rows 8, 9.
**Validation:** V2 cwd only; V4 SIMD line index, pool, Mailbox; V6 cache; V7 any source; MANIFESTO B (one owner, the pool dies with its jobs). Complete at creation: no partial document is published.

### Step 7: Runtime faults
**Scope:** `jam/jam_style/jam_StyleCustom.cpp`; `jam/cast/style.md` and `eve/Source/layout/style.css` (one colour row each); `jam/jam_finder/finder/jam_PreviewPane.h`, `.cpp`.
**Action:**
1. `getPaneMetric` reads the config of `StyleManager::getStyleSheet()`, the form of its siblings (A24, fault 3). `isCellGrid` keeps the `sheet` test.
2. Add a colour row for `juce::ListBox::backgroundColourId` to the jam colour-id table, in the form of the `TextEditor` colour rows. Add `--ListBox--backgroundColourId: transparent` to `.appearance` and `.appearance.DARK` of `style.css` (fault 4). CONDUCTOR reads the `TextEditor` colour row form in `jam/cast/style.md` and pastes it into the prompt.
3. `PreviewPane`: a `ParseJob` (form A23) maps the file and parses it on the pane's own `parseThreads` pool (`jam_PreviewPane.h:49`). `handleAsyncUpdate` builds the complete `FilePreviewComponent` from each finished job of the current `path` (`jam_PreviewPane.cpp:107-124`, fault 5). A new `path` replaces the job in its slot (`parseJobs.setJob`, `:68`).
**Inventory:** A23, A24; P6.
**Validation:** R73 *"STYLE DRIVEN from css"*. R76 *"message thread blocked"* is gone: `jam_finder` has no wait with no limit on the message thread.

### Step 8: Finder rows, modes and result
**Scope:** `jam/jam_finder/finder/*`.
**Action:**
1. The finder tree holds the request rows `source`, `directory` (`dir`), `query`, `expect`, `multi`, `history`, `sink`, `scheme`, `walker`, `walkerSkip`, and `defaultMode`.
2. The walk opens in `finder` mode (R71). A `source` opens in `fuzzy` mode. `defaultMode` holds that mode.
3. `cancel`: when `mode` is `defaultMode`, the result is abort. Else `mode` becomes `defaultMode`. (R71: escape returns to Finder mode. fzf: escape aborts a list.)
4. `multi`: `DirectoryListComponent::setMultipleSelectionEnabled`. `toggle` (tab) flips the row and moves down.
5. `expect` is a list of `juce::KeyPress` descriptions. `FinderComponent::keyPressed` compares the key with each (`juce::KeyPress::createFromDescription`, `KeyPress` equality) before the command manager. A match accepts with that key.
6. The result is written last to the finder tree:
   1. `key`: the pressed expect key, or empty.
   2. `selection`: the selected lines, one on each line, relative to `dir`.
   3. `status`: `0` accept, `1` no match, `130` abort (A33). The hosts listen to `status`.
7. `history`: the accepted query is appended to `getUserCacheDirectory (cacheName)` child `history` child `<history>`. The commands `previousHistory` and `nextHistory` set `query` from it (fzf `--history`).
**Inventory:** A33; P5; Names rows 12, 14.
**Validation:** R74 fully event driven. V8 isomorphic (fzf `--expect`, `--multi`, `--history`, exit status). One result lane for every host.

### Step 9: Protocol operation `finder` and the reply
**Scope:** `jam/jam_terminal/processor/jam_TerminalProcessor.h`, `.cpp`; `jam/cast/terminal.md`; `eve/Source/EVETerminalProcessor.h`, `.cpp`; `eve/Source/EVEView.h`, `.cpp`; `eve/Source/layout/parameters.md`; `eve/cast/identifiers.md`.
**Action:**
1. `terminal.md`: `EveOperation` row `finder` = 3; id `finderRequest`.
2. `finderOperation { "finder" }` goes into `eveOperations`. `eveConstruction` is sized `map::EveOperation::finder + 1`. Its slot fires `events.get (Id::finderRequest, arguments.data(), size)` with the raw `key=value` list (A25).
3. EVE: a `finderRequests` FIFO and a `numFinderRequests` count row (runtime), in the form of `commands` and `numCommands` (P7). The message-thread drain calls `setFinderRequest (std::string_view arguments)`.
4. `setFinderRequest` decodes each key with `getArgumentValue` and `applyToDecodedText` (A25) into the finder tree rows (Step 8). Then it sets `finderDirectory` (the open lane of today, `EVEView.cpp:362-372`).
5. The `finder` command (ctrl+f, `EVEView.cpp:608-613`) calls `setFinderRequest ("sink=open")`. The key and the protocol use one lane (V1).
6. EVEView listens to the finder `status`. It dismisses the menu and clears `finderDirectory`. Then it uses the `sink` table:
   - `open`: write the `url` row of the one selection and call `openFile()` (`EVEView.cpp:783-814`).
   - no sink: write the report.
7. `setFinderReport` writes `ESC ] 1337 ; EVE ; finder ; status=<n> ; key=<encoded key> : <base64 of selection> BEL`. It encodes with `juce::Base64::convertToBase64` into one `juce::MemoryOutputStream`, then calls `addInput` (A27, A28).
8. The modal callback of `showMenu` writes `status` 130 when the menu closes without a result (`EVEView.cpp:908-913`).
**Inventory:** A25-A28; P7, P8; Names rows 10, 11, 13.
**Validation:** SPEC.md:216-219 one envelope. V1 one lane. The reply reaches the client that sent the request through the pty, as a terminal report does.

### Step 10: The `eve finder` client
**Scope:** `eve/Source/shell/eve`; `eve/Source/shell/powershell_integration.ps1`.
**Action:**
1. `eve finder [key=value …]`: under `$TMUX`, the request goes in a tmux passthrough (`ESC P tmux; … ESC \`). ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."*
2. In both cases:
   1. In a subshell, save the tty mode and set the trap that restores it. Run `stty -echo -icanon`: ctrl+c stays a signal (`PLAN-finder-model.md:181`).
   2. Write `ESC ] 1337 ; EVE ; finder ; <encoded keys> BEL` to `/dev/tty`.
   3. Read `/dev/tty` up to BEL. Restore the mode.
   4. Decode the payload (`base64 -d`).
   5. Print `key` as the first line when `expect` was given (fzf `--expect` form), then the selection.
   6. Exit with `status`.
3. PowerShell: the same request and reply, with `$Host.UI.Write` and `[Console]::In`.
**Inventory:** A29-A31.
**Validation:** V1: any CLI, one path. An nvim client sends the same request with `vim.tty.request` and reads the reply in `on_response` (A30).

### Step 11: EVE host
**Scope:** `eve/Source/EVEView.h`, `.cpp`.
**Action:**
1. EVEView owns `jam::FinderIndex finderIndex { getTerminalProcessor().getModel(), "eve" }`, declared before `ephemerals`, so each finder dies before the index.
2. `addFinder` passes the index, the Model and the `markdown` style to `FinderComponent` (`EVEView.cpp:867-886`).
3. `getFinderHeight` reads the index through `FinderIndex` (`:918-931`).
**Validation:** R56-R58, R64. The popup host does not change.

### Step 12: The cell CLI `finder` [REMOVED 2026-12-03]
ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."* `eve/cli/` does not exist. This step is not run.
**Scope:** new project `eve/cli/`: `project-info.md`, `cast/spell.md`, `Source/Main.cpp`, `Source/FinderProcessor.h`, `.cpp`.
**Action:**
1. `project-info.md`, in the form of tit's (A32):
   - `juceTargetFunction | juce_add_console_app`, `targetName | finder`, `productName | finder`;
   - the `@user-module` rows of tit, plus `jam_fuzzy`, `jam_subprocess`, `jam_finder`;
   - `styleSheet | ../../jam/jam_tui/page/style.css` (tit `:227`).
2. `Application : jam::TerminalApp`. `shouldRunWindow` returns `true`: the display opens the controlling terminal (Step 4).
3. `createProcessor` gives `FinderProcessor : jam::TerminalAppProcessor`. It owns the Model, `jam::FinderIndex (model, "eve")`, and the `jam::FinderComponent` as the window content.
4. The arguments are the protocol keys, `key=value` (one vocabulary).
5. Source order of fzf (A35): `source`; else, when stdin is a terminal, `FZF_DEFAULT_COMMAND` or the walk; else stdin. Stdin is read to the end through the `command` path of Step 6, on fd 0.
6. On `status`:
   1. Write `key` (when `expect` is set) and `selection` to stdout.
   2. `setApplicationReturnValue (status)`.
   3. `quit()`.
**Inventory:** A14, A32, A33, A35; P9.
**Validation:** V5 *"tmux cell CLI"*. One source of the components (V1). Cells through `StyleTerminal` with `fontSize: 1em` (R69, `isCellGrid`).

### Step 13: Hand over
1. ARCHITECT builds EVE (`cast cast/spell.md --debug`) and tests.
2. After the runtime report: @Auditor once, then the @Pathfinder doxygen pass (R75).

## Acceptance (ARCHITECT tests)

1. `ctrl+f` at `~`: the finder opens at once. The message thread does not block. Images in the terminal keep decoding during a walk.
2. A second EVE start shows the index of a known folder at once (from `~/.cache/eve/index/`).
3. Pane outlines and padding show. The list background is the pane background.
4. A Markdown file in the preview does not stop the typing in the search bar.
5. `eve finder` in EVE prints the selected path. `eve finder expect=ctrl+v` prints `ctrl+v` and the path when ctrl+v accepts. Escape exits with 130.
6. `eve finder source="git ls-files"` lists the command output in fuzzy mode.
7. In tmux, `eve finder` reaches EVE through the passthrough. `vim $(eve finder)` opens the selection.
8. tit opens its window as before. `tit --help | cat` prints the help.

## BLESSED Alignment

- **Bound:** `FinderIndex` owns its pool, jobs, document and `Fuzzy::Finder`. The Finder dies before its document. Each host declares its index before its finder.
- **Lean:** one iterator per OS with no stat; one document type for lists; one component set for three hosts.
- **Explicit:** every key, row, status and operation is a table row or a named constant.
- **SSOT:** the document is the one source of the items. The finder tree holds the request and the result. The key and the protocol use one request lane.
- **Stateless:** the components react to Model rows. The hosts react to `status`.
- **Encapsulation:** `jam_finder` knows no host. The decoder only fires an event.
- **Deterministic:** the same source gives the same sorted document. The cache file is replaced whole.

## Risks

1. **nvim and `~/.config`.** The nvim Lua client is not in the named scope (V5). `~/.config` belongs to MACHINIST (CAROL.md Roles). The protocol reply works with `vim.tty.request` (A30).
2. **SPEC and code differ on the command lane.** SPEC.md:234-236 says `CommandManager::invokeDirectly`. The code calls `editor.invoke` (`EVEView.cpp:945-954`). This plan does not touch that lane.
3. **Windows display.** Step 4.2 depends on a read of `jam_TerminalDisplay_windows` that this plan has not done.
4. **Hidden files.** The fzf walker shows hidden files by default (A34). The EVE walk of today hides them (`DirectoryIndex.cpp:104`). The walk follows fzf (V8).

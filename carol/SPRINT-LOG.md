# SPRINT-LOG.md

**Project:** EVE — Embeddable Viewport Endpoint
**Repository:** /Users/jreng/Documents/Poems/dev/eve
**Started:** 2026-08-30

**Purpose:** Long-term context memory across sessions. Tracks completed work, debts paid, and debts deferred to the inter-sprint ledger (`DEBT.md`). Written by PRIMARY agents only when ARCHITECT explicitly requests.

---

## ⚠️ CRITICAL RULES

**AGENTS BUILD CODE FOR ARCHITECT TO TEST**
- Agents build/modify code ONLY when ARCHITECT explicitly requests
- ARCHITECT tests and provides feedback
- Agents wait for ARCHITECT approval before proceeding

**AGENTS NEVER RUN GIT COMMANDS**
- Write code changes without running git commands
- Agent runs git ONLY when user explicitly requests
- **When committing:** Always stage ALL changes with `git add -A` before commit

**SPRINT-LOG WRITTEN BY PRIMARY AGENTS ONLY**
- **COUNSELOR** writes to SPRINT-LOG
- Only when user explicitly says: `"log sprint"`
- No intermediate summary files
- Latest sprint at top, keep last 5 entries

**⚠️ NEVER REMOVE THESE RULES**

---

<!-- SPRINT HISTORY STARTS BELOW -->
<!-- Latest sprint at top, oldest at bottom -->
<!-- Keep last 5 sprints, rotate older to git history -->

## SPRINT HISTORY

## Sprint: Migrate EVE Processors and View to `jam::Model` ✅

**Date:** 2026-12-11
**Duration:** one session

### Agents Participated
- CONDUCTOR: verified zero `juce::ValueTree` / `juce::UndoManager` / `juce::Value` leftovers in `Source/`, verified `jam_data_structures.cpp.o` compilation in `Builds/Release` with zero errors/warnings, and logged the sprint.

### Files Modified (6 total — commit `b89dfb1`)
- `Source/EVEProcessor.{h,cpp}`, `Source/EVETerminalProcessor.{h,cpp}` — migrated plugin and terminal processor state from `juce::ValueTree` to `jam::Model`.
- `Source/EVEView.{h,cpp}` — updated view listeners and bindings to `jam::Model`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Completed EVE cutover from `juce::ValueTree` to clean-room `jam::Model` with zero JUCE ValueTree remnants.

### State for Continuation
- Run `rm -rf Builds` before the next Release build so `EVE` object files rebuild on SDK `27.2` (eliminating `26.2` vs `27.2` LTO warnings when bundled by `end`).

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint: TextEditor event-driven scrolling, VISUAL drag stability, and ANSI 188 styling ✅

**Date:** 2026-12-06
**Duration:** 03:30

### Agents Participated
- CONDUCTOR — Sprint plan, ODE diagnosis of VISUAL/NORMAL scroll jump and `agy` `OSC 8` highlight, audit validation, Doxygen blocks for `jam_TextEditor.h`, this log.
- Engineer — `Id::scrollPosition` and `Id::previousMode` state wiring, `setViewToBounds` drift fix, JUCE `Viewport::autoScroll` drag repeat, `removeHeadBlocks` height compensation, `setWinsize()` stability, `setJobs()` live-block ordering, `style.css` ANSI 188 override, and all 5 audit fixes.
- Auditor — Comprehensive wholesale audit across `jam` and `eve` (5 findings, all confirmed and resolved).
- Housekeeper (`caroline --mcp`) — Invoked over `jam_TextEditor.h`; timed out at 3 min on the 1825-line header. CONDUCTOR applied the 3 Doxygen blocks directly via `saw`.
- Instrumentalist (`caroline --mcp`) — Debug ODE builds (`EVE` Standalone) and post-audit Release verification build (`libEVE_SharedCode.a` compiled clean; MCP timed out at 3 min during final link).

### Files Modified (6 total)
jam:
- `cast/gui.md:84, 96` — added `@id` `previousMode` and `scrollPosition`.
- `generated/jam_Gui.h:86, 98`, `generated/jam_Gui.cpp:78, 90` — added `Id::previousMode` and `Id::scrollPosition` definitions.
- `jam_gui/widgets/jam_TextEditor.h:848-850, 916-919, 1386-1399` — changed `removeHeadBlocks()` return type to `float`, added `isFollowingTail()` and `setCursorPosition()`, removed `previousMode` member, and updated Doxygen blocks.
- `jam_gui/widgets/jam_TextEditor.cpp` — routed vertical scroll through `state[Id::scrollPosition]` with clamped feedback (`setViewToEnd`, `setViewToRow`, `setViewToBounds`, `moveHalfPage`, `scrollDocumentStart`, `addBlocks`, `setNextBlock`); removed fractional-row subtraction in `setViewToBounds`; split `setCursorPosition` from `setCursor` and wired JUCE `beginDragAutoRepeat` + `viewport.autoScroll` for mouse drag; ordered `historyJob` before `liveJob` and gated `liveJob` on `getHistoryEnd() >= live.closedLine`; computed `setWinsize()` from `getLocalBounds().withTrimmedRight (viewport.getScrollBarThickness())` so `statusBar` show/hide never emits `SIGWINCH`; moved `previousMode` into `state[Id::previousMode]`; extracted `isFollowingTail()`; removed duplicate `setSingleStepSizes` in `lookAndFeelChanged()`.
eve:
- `Source/layout/style.css:92` — added `--Ansi--colour188ColourId: var(--littleMermaid);` so `agy` `ESC[48;5;188m` link prefixes render subtly without affecting `OPEN` mode (`--TextEditor--linkLabelBackgroundColourId`).

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Eliminated upward scroll drift during VISUAL mouse drag by removing fractional-row subtraction in `setViewToBounds`, separating cursor-only `setCursorPosition` from `keepCursorVisible`, and delegating edge auto-scroll to JUCE `Viewport::autoScroll`.
- Eliminated 1-viewport jump and scrollback wipe on `TERMINAL -> VISUAL / NORMAL` by keeping `setWinsize()` independent of `statusBar` visibility (no `SIGWINCH` on mode change) and gating `liveJob` installation on `getHistoryEnd() >= live.closedLine`.
- Proved via raw SGR ODE trace that `agy` emits `ESC[34;48;5;188;4m` on char 0 of `OSC 8` links followed by `ESC[49m`; styled `--Ansi--colour188ColourId` to `var(--littleMermaid)` in `EVE` `style.css` without touching `OPEN` mode.
- Resolved all 5 Auditor findings: clamped `Id::scrollPosition` in listener reaction, moved `previousMode` to `state[Id::previousMode]`, unified `moveHalfPage`/`scrollDocumentStart` onto `Id::scrollPosition`, extracted `isFollowingTail()`, and removed redundant `setSingleStepSizes`.

### State for Continuation
- Post-audit `EVE` Release build compiled `libEVE_SharedCode.a` cleanly before the 3-minute MCP timeout during final link; run a fresh `cast` build when ready to test the Release binary.
- Stale completed Sprint 17 plan remains at `../jam/PLAN-console-view-and-text-editor-ux.md` (unmodified this sprint).

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint: Finder component style — ANSI 256 file-icon colours, LAF metadata styling, markdown tableCell fix, audit of last 2 sprints ✅

**Date:** 2026-12-04
**Duration:** 01:45
**Scope (ARCHITECT):** File-type `iconId` to `colourId` SSOT contract on `StyleCustom`/`StyleTerminal` (renderer-agnostic, shared with TIT `FileTreeComponent`, mapped to 256-colour ANSI palette); `FilePreviewComponent` metadata background, icon, label, and value `colourId`s resolved through LookAndFeel; runtime crash fix in `MarkdownDocument::BlockParser::addTableCells`; `/audit 2`, doxygen pass, `/log`.

### Agents Participated
- CONDUCTOR — `PLAN-finder-style.md` (with 5-layer inventory), Engineer briefs, validation reads, root-doc sync (`README.md`, `SPEC.md`), Doxygen blocks, this log.
- Engineer — Steps 1–6, LAF refactor (`0x4b00010`–`0x4b00013` + `StyleTerminal::getLineGraphics`), `DirectoryListComponent::ItemComponent::getRuns` colour fix, `addTableCells` crash fix, ANSI 256 `FileIconColour` switch, and audit Findings 1–7.
- Auditor — one comprehensive sweep over this sprint and the prior Instant preview sprint (8 findings, all confirmed and resolved).
- Housekeeper (`caroline --mcp`) — UMI module routing for JAM and Project Explorer for EVE and TIT. Doxygen template (`~/.config/caroline/templates/doxygen.md`) failed validation inside Caroline; CONDUCTOR wrote the 4 Doxygen blocks directly.
- Instrumentalist (`caroline --mcp`) — post-audit Debug verification build (exit code 0, zero warnings).

### Files Modified
jam:
- `cast/style.md` — added 4 `filePreviewMetadata*ColourId` entries (`0x4b00010`–`0x4b00013`) and `## FileIconColour` mapping all 29 file/folder `map::IconId` entries to `map::ColourId::ansiColour<N>ColourId`.
- `cast/spell.md` — added `map::fileIconColour` (`jam::HashMap<int, int>`) declaration and definition rows.
- `cast/markdown.md` — added `@id` `tableCell`.
- `generated/jam_Style.{h,cpp}`, `generated/jam_Markdown.{h,cpp}` — regenerated by `cast`.
- `jam_style/jam_StyleCustom.{h,cpp}` — added `getFileIconColourId (int)` (fallback `ansiColour250ColourId`); wired `drawFileTreeItem` to `getFileIconColourId`; collapsed duplicate `paintTokenRight` branches (Audit F4).
- `jam_terminal/style/jam_StyleTerminal.{h,cpp}` — added `getLineGraphics` override resolving `Id::colour` span tokens via `findColour`; changed `getMonoFonts()` bindings to `const auto&` (Audit F1).
- `jam_finder/finder/jam_DirectoryListComponent.{h,cpp}` — stored `iconId` on `ItemComponent`, resolved `iconColour` via `style.getFileIconColourId (iconId)`, and cleared baked `run.colour` to transparent in `getRuns` so `paintRuns` applies live `iconColour`/`labelColour`.
- `jam_markdown_graphics/component/jam_FilePreviewComponent.{h,cpp}` — built metadata `Document` with plain `AttributedChar {}` cells and `Id::colour` tokens; applied `filePreviewMetadataBackgroundColourId` in constructor and `lookAndFeelChanged()`.
- `jam_markdown/document/jam_MarkdownBlockParser.cpp` — guarded `columnKey` (`Id::tableCell` fallback) and `headingKey` with `juce::Identifier::isValidIdentifier`.
- `jam_markdown/document/jam_MarkdownDocument.{h,cpp}` — removed dead `addCodeBlock` (Audit F2).
- `jam_markdown_graphics/style/jam_StyleMarkdown.{h,cpp}` — changed `float&` to `float` in `getRowConstruction` (Audit F3) and brace-initialized 4 structured bindings (Audit F6).
- `jam_fuzzy/finder/jam_BonusMatrix.{h,cpp}` — marked `Result::isMatch()` `constexpr` (Audit F5); renamed `r` to `result` and inlined `RankedResult` (Audit F7).

eve:
- `Source/layout/style.css` — added `--FilePreview--metadataBackgroundColourId`, `--FilePreview--metadataIconColourId`, `--FilePreview--metadataLabelColourId`, and `--FilePreview--metadataTextColourId` in `.appearance`.
- `README.md`, `SPEC.md` — synced Shell API (`eve finder`), Markdown full-view status (`Done`), Preview component description, and terminal Model rows (`numFinderRequests`, `shellNotFound`) (Audit F8).
- Deleted `PLAN-finder-style.md` (completed).

### Alignment Check
- [x] BLESSED principles followed — single `StyleCustom::getFileIconColourId` contract shared by `FileTreeComponent`, `DirectoryListComponent`, and `FilePreviewComponent`; zero shadow state; pure LAF colour resolution.
- [x] NAMES.md adhered — `getFileIconColourId` joins `getFileIconId`; `Id::tableCell` joins `Id::tableRow`; `r`/`rr` replaced with `result`.
- [x] MANIFESTO.md principles applied — eliminated `GlyphArrangement::Fonts` copy in transit and dead `addCodeBlock`.
- [ ] Housekeeper `doxygen` template (`~/.config/caroline/templates/doxygen.md`) failed validation in Caroline; the 4 new declarations were documented by CONDUCTOR directly.

### Problems Solved
- **Monotone / flat Finder icons.** `ItemComponent::getRuns` baked opaque `TextEditor::textColourId` into `run.colour`, causing `Run::paint` to ignore `iconColour`/`labelColour`. Clearing `run.colour` to transparent and mapping `## FileIconColour` to the 256-colour ANSI palette gave distinct, renderer-agnostic hues across EVE and TIT.
- **Flat preview metadata.** `FilePreviewComponent` now sets `filePreviewMetadataBackgroundColourId` on its `properties` editor and emits `Id::colour` spans resolved by `StyleTerminal::getLineGraphics`.
- **`jam::Colours` truecolor assert.** Replaced 10-bit `AttributedChar::colourId` encoding with 32-bit LookAndFeel IDs (`0x4b00010`–`0x4b00013`) resolved through `StyleTerminal::getLineGraphics`, keeping `terminalColourId` at `0x25c`.
- **`end/comparison.md` crash.** Empty/symbol-only markdown table header cells asserted in `juce::Identifier`; guarded with `juce::Identifier::isValidIdentifier` and `Id::tableCell` fallback.

### State for Continuation
- Post-audit Debug build of EVE passed cleanly (exit code 0, zero warnings); the 4 Doxygen-only header comment edits followed that build.
- `~/.config/caroline/templates/doxygen.md` has a template validation error (MACHINIST scope).
- Nothing from this sprint is committed.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000` — Windows runtime test of the image preview (unchanged).

---
## Sprint: Instant preview — one layout path, one block per step, preview content over metadata, Finder faults [1] [2] [4], audit of Finder Anywhere ✅

**Date:** 2026-12-03
**Duration:** one session. The start time is not recorded.
**Scope (ARCHITECT):** *"TextEditor now serves as the SSOT of Text rendering widget. setReadOnly (true), becomes preview widget FOR MARKDOWN, StyleMarkdown"*; *"IF you can ensure, the rendering ALWAYS INSTANT, never block message thread. which currently is not"*; *"text is text, layout is layout, everything IS IDENTICAL, SSOT. the only difference is: LookAndFeel."*; the runtime reports [1], [2], [4]; the runtime fixes *"cd to end - ctrl+f crash"*, *"scrollbar gutter full pane"*, *"metadata bounds get gutter, wrong"*, *"metadata should be StyleTerminal, but with iconId, each data has its own symbol"*; then `/audit` of the last sprint (Finder Anywhere) and this session's work, the doxygen pass, `/log`.

### Agents Participated
- CONDUCTOR — the plan `PLAN-instant-preview.md`, the briefs, the read of each Engineer change, the root-doc sync, the hand-written doxygen of the large headers, this log.
- Engineer — Steps 1 to 8 and R1 to R3, then audit tranches 2, 3 and 4, then `rm` of `PLAN-preview-layout.md`, `PLAN-fuzzy-finder.md` and `PLAN-instant-preview.md`.
- Auditor — one sweep over both scopes. Each finding was read against its clause. Rejected with a read: B-F3, B-F13, A1-F1, C-F1, C-F2 (ARCHITECT ruling), and one part of C-F5. C-F4 closed by the sink ruling. All others resolved in code or docs.
- Housekeeper (`caroline --mcp`) — doxygen of `jam_ThreadPoolJobs.h` (17 edits), `jam_ListPane.h` (8), `jam_PreviewPane.h` (8), `jam_FilePreviewComponent.h` (4). CONDUCTOR read each block against the code and rewrote the false ones.
- Instrumentalist (`caroline --mcp`) — Debug builds (no errors, no warnings) and the scout profiles of Step 9.

### Files Modified
jam:
- `jam_gui/widgets/jam_TextBlock.{h,cpp}` — `viewWidth`: the width of the last layout. The `TextBlock (std::unique_ptr<Document>)` constructor builds the index only.
- `jam_gui/widgets/jam_TextEditor.{h,cpp}` — one layout path. `setDocuments` replaces the content with no layout. `setNextBlock` lays out one block per step, from the view outward, for each cause (new block, resize, style change). `setLiveBlock` and `setBlocks` are deleted. `isImageVisible` and `removeHiddenImageBoxes`: a read-only editor keeps image boxes only for visible lines; the image of a visible box comes from `StyleCustom::getLineImage` (`jam_TextEditor.cpp:2571`). `getTerminalBounds` trims the scrollbar strip only when the bar shows or the editor is editable (R2).
- `jam_markdown/document/jam_MarkdownDocument.{h,cpp}`, `jam_MarkdownBlockParser.cpp` — `getDocuments (text, origin, linesPerDocument)`: slices cut at a root block start, with the reference definitions of the whole text. `isHeading`; `getSliceStarts` under `#if JUCE_MODULE_AVAILABLE_jam_style`.
- `jam_style/jam_StyleCustom.{h,cpp}`, `jam_markdown_graphics/style/jam_StyleMarkdown.{h,cpp}` — `getLineImage (line, box, scale)` (`jam_StyleCustom.h:121`): `StyleMarkdown` draws the diagram only for a visible box. `getOrCreateDiagramBox` writes the box and its `Id::imageHash` only (`jam_StyleMarkdown.cpp:279-294`). `getPixelBounds (cellBounds, scale)`.
- `jam_markdown_graphics/component/jam_FilePreviewComponent.{h,cpp}` — complete at construction: content on top, metadata (StyleTerminal, one icon per row) under it. `setFile` and the markdown fence are deleted.
- `jam_finder/finder/jam_PreviewPane.{h,cpp}` — `ParseJob` builds documents and file properties off the message thread; `handleAsyncUpdate` builds the complete component.
- `jam_finder/finder/jam_FinderIndex.{h,cpp}` — `getFile (documents, line)`; `HistoryJob`, `setHistory`, `readHistory` (history file read off the message thread).
- `jam_finder/finder/jam_DirectoryListComponent.{h,cpp}` — the rows read the snapshot of the result set (`getDocuments`); paint test with `std::any_of`.
- `jam_finder/finder/jam_FinderComponent.{h,cpp}`, `jam_ListPane.{h,cpp}` — the selection echo is deleted ([2]); history through the index; the vblank runs `setResults` and `setHistoryLines`.
- `jam_fuzzy/finder/jam_BonusMatrix.{h,cpp}` — `ResultSet` holds the snapshot that the search read.
- `jam_core/document/jam_DirectoryDocument.cpp:7` — the root is named `Id::directory` (R1).
- `jam_core/concurrency/jam_ThreadPoolJobs.h`, `jam_style/style_manager/jam_StyleManager.{h,cpp}` (`getDisplayStyle`), `jam_terminal/buffers/jam_TerminalEncoder.{h,cpp}` (`writeOscStart` public, 4 users), `jam_tui/app/jam_TerminalApp.cpp`, `cast/style.md` (four `IconId` rows), `cast/finder.md` (`sink` row deleted).
- Doxygen: the headers above, written by hand or by the Housekeeper and checked against the code.

eve:
- `Source/EVEView.{h,cpp}` — the sink runs from the modal callback after the popup ends ([4]); fuzzy Enter pastes the quoted paths at the caret ([1]); `setFinderRequest (arguments, sink)`: a protocol request has no sink, ctrl+f has `open`; `finderEvents` and `registerFinderEvents`; `getDisplayStyle` for the zoom step and the finder rows.
- `Source/EVETerminalProcessor.{h,cpp}` — `addToLane` asserts an unknown lane; Windows `getConsoleHandle`.
- `Source/shell/eve` — a subshell, `stty -echo -icanon`, `exit "$status"`.
- `Source/layout/default-eve.md`, `SPEC.md` (D6 to D9, the `finder` reply), `README.md`, `CLAUDE.md`, `PLAN-finder-0-tracker.md`, `PLAN-finder-3-anywhere.md`, `PLAN-finder-model.md`, this log (four `[CORRECTED 2026-12-03]` lines) — synced with the code.
- Deleted: `PLAN-preview-layout.md`, `PLAN-fuzzy-finder.md`, `PLAN-instant-preview.md`.

### Alignment Check
- [x] BLESSED principles followed — one entry path and one layout path; each block laid out whole; the parse builds complete documents and the editor does not reshape them.
- [x] NAMES.md adhered — `setDocuments` joins `FinderIndex::setDocuments`; `getDocuments` joins `getDocument`; `viewWidth` is the parameter name of `setBlock`.
- [x] MANIFESTO.md principles applied — `ResultSet` holds its snapshot, so the rows never read a newer snapshot than the results.
- [ ] The doxygen hygiene command `ninja doxygen` has no target in jam or EVE. The XML is not regenerated (`<leader>bd`).
- [ ] The doxygen comment edits are not compiled. The last build ran before them.

### Problems Solved
- **[4] crash on open markdown.** The sink ran inside the Finder's own call stack and cleared the ephemerals that held it. The sink now runs from the modal callback, after `ModalComponentManager` ends the popup.
- **[2] tree stuck at row 1.** The `Id::path` attachment selected the list row again; the parent row is not a line, so it fell to row 1. The echo is deleted.
- **[1] fuzzy Enter.** It pastes the shell-quoted paths at the caret, as a file drop does (fzf parity).
- **Blocking layout.** Every cause now lays out one block of at most `TerminalSwap::linesPerBlock` lines per step. Profiles (scratchpad `profile-xml.md`, `profile-markdown.md`): `editor block layout` 102 calls, median total 387.7 ms for `jam/docs/xml/index.xml`; 12 calls, 99.6 ms for `test/markdown.md`.
- **R1 assert after `cd`.** `DirectoryDocument` left its root id null; the swap reader built an empty `juce::Identifier`. The root is now named.
- **R2, R3.** The scrollbar strip and the metadata style, as above.
- **Audit.** eve/cli text corrected per ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."* Sink ruling: every protocol request gets one reply; `sink=open` is internal to ctrl+f.
- **Mistakes owned.** My brief was wrong about `setFolder` order (D1; the Engineer was right). The first Housekeeper stall was not the hygiene step (`caroline/Source/Processor.cpp:284-292`).

### State for Continuation
- Engineer protocol slips: several applies without a dry run (tranches 1, 2, 3); one apply and dry run in parallel (tranche 4). Each change was read and accepted against its brief.
- Caroline limits: the `doxygen` preset has `contextLength 8192` (`~/.config/caroline/settings.md:26`). A header over about 10 KB ends its slice with no `endTurn`, and the job writes no report (`caroline/Source/Processor.cpp:377-396`). One run passed the 1800 s MCP idle timeout. The template's `ninja doxygen` hygiene fails in jam and EVE.
- The handoff entry below (Finder Anywhere, `Remaining` 1 to 3) is not re-read in this session. Read its items against the code before any action.
- `EVEView.cpp:843-849`: the EVE markdown reader still parses on the message thread.
- Build Debug and run: ctrl+f open markdown, fuzzy Enter, `../` at row 0, `cd` then ctrl+f, a large markdown and a large code preview.
- Nothing from this sprint is committed.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000` — Windows runtime test of the image preview (unchanged).

---

## Handoff to CONDUCTOR: Finder Anywhere — second runtime report open

**From:** CONDUCTOR
**Date:** 2026-12-02
**Status:** In Progress

### Read First
1. `PLAN-finder-3-anywhere.md` — the locked plan, Steps 1–13. Steps 1–12 are in the code.
2. This entry, `Remaining` — the second runtime report of ARCHITECT. No cause is read yet.
3. `jam/jam_finder/finder/jam_FinderIndex.cpp:96-176`, `:245-280` — the walk, after the work-sharing fix.
4. `jam/jam_finder/finder/jam_SearchPane.cpp`, `jam_FinderComponent.cpp` — the search bar and the key path.
5. `jam/jam_gui/widgets/jam_SearchBar.{h,cpp}` — the search bar: a `jam::TextEditor` in prompt mode with no size or padding of its own.

### Context
The finder becomes an fzf-isomorphic component in the jam module `jam_finder`. Two hosts use one source: the EVE popup and the EVE terminal protocol operation `finder`. [CORRECTED 2026-12-03] The cell CLI `finder` in `eve/cli/` is removed. ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."* The index is any list of lines; the default source is the walk of the cwd. The run is gated: no explicit `no gate`. After the code, CONDUCTOR waits for the runtime report of ARCHITECT. Then @Auditor runs once, then the @Pathfinder doxygen pass, then `/log` on instruction.

### Completed
- Steps 1–11 of the plan are implemented. The files exist (Glob this session): `jam/jam_core/file/jam_RangedDirectoryIterator.{h,cpp}`, `file/native/jam_RangedDirectoryIterator_{posix,windows}.cpp`, `jam/jam_core/document/jam_ListDocument.{h,cpp}`, `jam/jam_finder/` (14 files). [CORRECTED 2026-12-03] `eve/cli/` does not exist; Step 12 is removed.
- First runtime report, fault: rendering garbage (bold text, highlight bleed, broken results after typing) and the quit leak `juce::LeakedObjectDetector<jam::Array<char32_t, juce::DummyCriticalSection>>`. Cause: `DirectoryListComponent::refreshComponentForRow` ignored `existingComponentToUpdate`. JUCE requires the model to update it or delete it (`juce_ListBox.h:83-88`); `RowComponent::update` resets to the return value (`juce_ListBox.cpp:183`). Fix: the function takes the old component into a `std::unique_ptr` and returns a new `ItemComponent` (`jam_DirectoryListComponent.cpp:156-164`, saw tx 20261202T043227-0a5359). Not yet confirmed by a runtime test.
- First runtime report, fault: slow index. Cause: one pool job for each folder; each finished job runs `jobs.contains` and `removeFirstMatchingValue` under one lock (`juce_ThreadPool.cpp:349-426`). Fix: each `WalkJob` walks its subtree from a local `std::deque`, and hands a folder to a new job only while `indexJobs.getNumJobs() < indexJobs.getNumThreads()` (`jam_FinderIndex.cpp:106-150`). `addWalk` owns the open-job count (`:275-279`); `setRoot` resets it (`:256`, `:261`). saw tx 20261202T043539-01a820. CONDUCTOR read every applied line against the brief. The speed is not measured.
- Glass question ("why diverge? why not SSOT?"): answered with citations. The window path is `StyleTheme::prepareWindow` → `Window::setStyle` → `StyleWindow::apply` + `BackgroundBlur::enable` (`jam_StyleTheme.cpp:275-286`, `jam_Window.cpp:112-131`). The popup path is `preparePopupMenuWindow`: `setOpaque (false)`, then a `callAsync` with `StyleWindow::setMenu` + `BackgroundBlur::enable` (`jam_StyleTheme.cpp:251-273`). The code gives no rationale for two paths. No change made.

### Remaining
1. Second runtime report of ARCHITECT (2026-12-02), verbatim steps and results. Owner: CONDUCTOR. Cause not read for the first three items:
   - "open eve at root" → "open finder, blank."
   - "type at search bar, backspace becomes whitespace"
   - "dismissed finder" → "cd to end" → "~2 min blocking UI (message thread)"
   - "search bar IS TOO FUCKING SMALL, TOO SHORT for ONE LINE. must have INNER PADDING". Design fault, read: `FinderComponent::resized` derives the search pane height from the pane border + `cellHeight` (`jam_FinderComponent.cpp:188-193`), and `SearchPane` stretches the bar over `getContentBounds()` (`jam_SearchPane.cpp:26`). `jam::SearchBar` owns no height and no padding (`jam_SearchBar.h:19-41`, `.cpp:5-18`). The pane has nothing to do with the bar height. The bar height is text height + its own padding, per ARCHITECT: "text 12, pading 4, SearchBar height 20."
2. For each item: read the owner API (doxygen first), the call chain and the nearest sibling before any fix (conductor.md, Owner API before any fix). The ~2 min block after `cd` happens with the finder dismissed: trace what runs on the message thread on a `finderRoot` or cwd change (the `FinderIndex::handleAsyncUpdate` publish, the `Fuzzy::Finder` replacement, and `Fuzzy::Finder::Impl` in `jam_BonusMatrix.cpp`, which owns its own `juce::ThreadPool` and calls `removeAllJobs (true, 4000)` in its destructor). Use `whatdbg` (`pause`, `stackTrace` on the message thread) during the block for runtime evidence.
3. Walk speed measurement: a `scout` manifest with a workload that ends by itself. None exists. Owner: CONDUCTOR writes the manifest; @Pathfinder runs it.
4. ARCHITECT rebuilds and tests: `cast cast/spell.md --debug` in `eve/`.
5. After a clean runtime report: @Auditor once, then the @Pathfinder doxygen pass, then `/log` on instruction.

### Key Decisions
- "read /contract in full. dont fix the symptoms, fix the cause. fix the design, design by contract. /go"
- "be careful with the image cache invalidation, might related to OS chrome and vulkan. dont just hack and fix symptoms, dont break related component."
- "padding is metrics, must come from css"
- Pane padding in the base: "Parallel session" (AskUserQuestion answer). Then: "parallel session done."
- "why PaneComponent has anything to do with SearchBar?"
- "SearchBar gui == text height. absolutely wrong. text 12, pading 4, SearchBar height 20."
- "jam::Format, jam::Strings"
- "NO CUSTOM SCRIPT ALLOWED. USE SAW"
- "if getMetric cant get what you need, DONT FUCKING HACK. fix the design"
- The vision and index rulings V1–V8 are quoted verbatim in `PLAN-finder-3-anywhere.md`, Context.

### Files Modified
- `jam/jam_core/file/jam_RangedDirectoryIterator.{h,cpp}`, `native/jam_RangedDirectoryIterator_{posix,windows}.cpp` — new iterator, no stat for each entry (Step 1).
- `jam/jam_core/document/jam_ListDocument.{h,cpp}`, `jam_DirectoryDocument.{h,cpp}` — list document; `DirectoryDocument` derives from it (Step 2).
- `jam/jam_core/file/jam_File.{h,cpp}`, `jam/cast/core.md` — `getUserCacheDirectory`, id `cache` (Step 3). `jam/cast/core.md:202` has `status`.
- `jam/jam_terminal/display/native/jam_TerminalDisplay_*`, `jam/jam_tui/app/jam_TerminalApp.cpp` — output on the controlling terminal (Step 4).
- `jam/jam_finder/` (new module), `jam/cast/finder.md` (new; `sink` row after `selection`), `jam/cast/spell.md` — the moved finder components and `FinderIndex` (Steps 5, 6, 8).
- `jam/jam_finder/finder/jam_DirectoryListComponent.cpp:156-164` — row ownership fix.
- `jam/jam_finder/finder/jam_FinderIndex.{h,cpp}` — work-sharing walk (`.h:29`, `:74`; `.cpp:98-150`, `:171`, `:256`, `:261`, `:275-279`).
- `jam/jam_style/jam_StyleCustom.cpp`, `jam/cast/style.md`, `eve/Source/layout/style.css`, `jam_PreviewPane.{h,cpp}` — runtime faults of Step 7.
- `jam/jam_terminal/processor/jam_TerminalProcessor.{h,cpp}`, `jam/cast/terminal.md` — protocol operation `finder` (Step 9).
- `eve/Source/EVETerminalProcessor.{h,cpp}`, `EVEView.{h,cpp}`, `layout/parameters.md`, `eve/cast/identifiers.md` (no `sink` row), `eve/project-info.md` — EVE host and request lane (Steps 9, 11). The EVE finder sources are deleted (moved to `jam_finder`).
- `eve/Source/shell/eve`, `powershell_integration.ps1` — `eve finder` client (Step 10).
- [CORRECTED 2026-12-03] `eve/cli/` does not exist. Step 12 (cell CLI `finder`) is removed. ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."*

### Open Questions
None.

### Next Steps
- Pick up at `Remaining` item 1. Trigger: the next session starts. Read every item's code path before a fix; fix the cause in the design, not the symptom.

## Sprint: Em dash covers the next cell — a fallback glyph keeps its em and takes a horizontal scale to its cell ✅

**Date:** 2026-11-25 to 2026-11-26
**Duration:** one session. The start time is not recorded.
**Scope (ARCHITECT):** *"just found defects with em dash rendering with our TerminalGraphics"*; *"fix the renderer. after that add RFC to ~/Documents/Poems/dev/fonts/ to add U+2014, U+2013 and U+2026 for all weight Display and Display Mono, and rebuild using ggwp"*; *"add test script to @test/ to check your em dash rendering fixes"*; *"i havent build any font yet. without Display's own dashes, the fallback must be correct first"*; `/audit doxygen pass /log`.

### Agents Participated
- COUNSELOR — root cause, briefs with exact code, the read of each change, the RFC, the test script, SPEC.md, the doxygen text, this log.
- Pathfinder — font facts, screenshot crops, the CoreText fallback face, the `Run` consumers, the doxygen pass and its corrections.
- Engineer — the renderer edits and the four audit fixes in code. One Engineer passed the 15-minute watchdog in a `ling` query after its edits were complete; I stopped it and read every line.
- Librarian — the width of U+2014 in a terminal (one cell).
- Auditor — one sweep: 6 findings, 6 validated, 6 resolved.

### Files Modified
jam:
- `jam_graphics/fonts/jam_GlyphArrangement.{h,cpp}` — new private `getHorizontalScale` (`.cpp:160-173`): a fallback glyph whose own advance is more than its cell takes the scale that makes its advance equal to the cell. `addGlyph` sets it on the run font (`:718`, `:729`). `Run::matches` compares it (`:772-773`). `findClusterGlyph` shapes the cluster against the face of its base as the last step (`:469-479`). `Run::fontSize` is gone, `Run::font` holds the one copy. A background run holds no glyph fields (`:662-663`).
- `jam_graphics/fonts/jam_GlyphRasterizer.{h,cpp}` — new `Key::isCellBoxUsed` (`.cpp:41-46`), the one place of the cell-box condition. `Key::getGlyphKey` takes `horizontalScale` (`:48-56`). One duplicate assert is gone.
- `jam_graphics/context/jam_CpuLowLevelGraphicsContext.h:280`, `jam_vulkan/context/jam_VulkanLowLevelGraphicsContext.cpp:1410` — pass the horizontal scale of the current font to the key, as the PDF context already does (`jam_PdfLowLevelGraphicsContext.cpp:553`).
- `jam_graphics/svg/jam_SvgFormat.cpp:170` — reads the height from `Run::font`.
- Doxygen: `jam_GlyphArrangement.h`, `jam_GlyphRasterizer.h`, `jam_GlyphAtlas.h`, `jam_CpuLowLevelGraphicsContext.h`, `jam_VulkanLowLevelGraphicsContext.h`; the banner at `jam_GlyphArrangement.cpp:446-449`.

eve:
- `test/dashes.sh` (new) — sections 1 to 5 draw U+2014, U+2013 and U+2026. Section 6 draws fallback controls: U+2015, U+2030, U+2031, U+2116 (Menlo, natural size) and U+0B9C, U+0BB3, U+0BA3 (wider than the cell, so they use the scale).
- `SPEC.md:836-839` — the horizontal-scale rule.

fonts:
- `/Users/jreng/Documents/Poems/dev/fonts/RFC-dash-ellipsis-glyphs.md` (new) — the three glyphs for six sheets, 0 open questions.

### Alignment Check
- [x] BLESSED principles followed — one cell-box condition, one copy of the run height, no guard added.
- [x] NAMES.md adhered — `isCellBoxUsed` joins `isSlantSynthesised`; `getHorizontalScale` takes the JUCE name.
- [x] MANIFESTO.md principles applied — the scale uses `getAdvance`, the owner API.
- [x] Doxygen warning check on the five edited headers: 0 warnings. The base config sets `EXTRACT_ALL`, so the check does not report undocumented members.
- [ ] The audit fixes are not compiled. ARCHITECT builds.
- [ ] Full doxygen regeneration (`<leader>bd`) not run.

### Problems Solved
- **Em dash 1.5 cells wide.** Display Mono has no U+2014. `findBundledFallback` gives NotoSansSymbols2, whose U+2014 advance is 1.0 em, and the cell is 0.613 em rounded up (`jam_GlyphRasterizer.cpp` `getMetrics`). Nothing limited the glyph to its cell.
- **Three versions.** The first scaled the font size (thin, low dash; against SPEC.md:833). The second scaled the ink edge (no right margin on U+2014 and U+2026). The third scales the advance, so both margins shrink equally. ARCHITECT ran the third on 2026-11-25 23:33; my read of that run found no fault.
- **Audit findings, all resolved:** (1) a cluster whose base and mark come from a fallback face drew the mark in the next cell; (2) SPEC missed the rule; (3) `Run::fontSize` duplicated the height of `Run::font`; (4) a background run computed fields that nothing reads; (5) one invariant asserted twice; (6) dead labels in `test/dashes.sh`.
- **Mistakes owned.** The RFC first had 7 open questions that reads answered. I told ARCHITECT that U+2015, U+2030, U+2031 and U+2116 were condensed; they come from Menlo at natural size. I gave scale values from the unrounded cell. I read the 8% gap of those four as the U+2014 margin fault.

### State for Continuation
- Build jam and EVE, then run `test/dashes.sh`, `test/clusters.sh` and `test/glyphs.sh`. The U+0B9C, U+0BB3 and U+0BA3 rows and every audit fix have not run. A compile error on `Run::fontSize` in another jam consumer (end, caroline, whelmed) shows a reader to move to `font.getHeight()`.
- Limit of finding 1: a cluster that stays two glyphs on its fallback face still draws each codepoint alone. Example: U+0915 U+094D in `test/clusters.sh`. `getClusterGlyph` accepts only one glyph (`jam_GlyphArrangement.cpp:439`).
- U+2013 from the fallback starts at the left of its cell, because its advance (0.5 em) is less than the cell. Display's own glyph replaces it.
- The fonts are not built. All `Display*.ttf` date from 4 and 7 Nov. After the ggwp build, copy the six fonts to `Source/fonts` and rebuild EVE. `/Users/jreng/Documents/Poems/dev/fonts/PLAN-dash-ellipsis-glyphs.md` exists and is not from this session.
- Not proven: a typeface with no font data keeps the HarfBuzz empty font (`jam_Typeface.h:105`), whose advance is not the glyph's. No face that reaches it was found.
- `ling` gave empty results for jam files. The `Run` consumer list came from the doxygen XML and file reads.
- Nothing from this sprint is committed.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000` — Windows runtime test of the image preview (unchanged).

---

## Sprint: Cross-platform terminal throughput, zero-rule compliance, and prompt sync ✅

**Date:** 2026-11-24 to 2026-11-25
**Duration:** Multi-session (ended 06:22 +0700)
**Scope (ARCHITECT):** Restore macOS `seq` throughput without breaking post-Windows cross-platform conformance or prompt sync. Non-negotiable rulings: *"0 rules: 0 alloc, 0 copy, 0 temp containers, 0 mutations, 0 new struct, 0 new pattern, 0 foreign semantics"*, *"juce::String usage beyond juce native API args, are forbidden"*, *"0 manual state management, 0 manual boolean, ALL MUST BE FULLY EVENT DRIVEN"*, *"if you still handrolled anything not using framework API OOTB, you will ALWAYS FAILED"*, *"identify code smells"*, *"fix all audit findings"*, *"comprehensive doxygen pass"*, *"/log"*.

### Agents Participated
- COUNSELOR — forensics synthesis, Design by Contract filtering of all Engineer, Auditor, and Pathfinder returns, `cast` Release builds, interactive `ZDOTDIR` benchmark verification, `macOS 27.2.1` `/truth` analysis, this log.
- Pathfinder — `bff685632` vs `HEAD` vs working-tree diffs, `scout` Live/Replay/Sample runs, bare `pty.openpty()`/`/dev/null`/`pipe` syscall benchmarks, comprehensive post-audit doxygen pass across 8 headers.
- Engineer — cross-platform hot-path rewrites, 0-rule and OOTB `juce::OutputStream` cleanups, tail-first synced history in `TextEditor`, all 7 validated audit fixes.
- Auditor (opus / inherit) — one full sweep across all 10 sprint-modified areas: 10 findings reported (7 validated and resolved, 3 PLAN-drift claims rejected as superseded by session rulings).

### Files Modified (17 sprint files)

jam (15):
- `jam_core/text/jam_AttributedString.{h,cpp}` (`.cpp:280-284, 407-419, 461-462, 539-578`) — added range-for in `set(int, std::string_view, AttributedChar)`, zero-copy OOTB `writePlainAtoms()` via `juce::OutputStream`, file-scope `linkBytes`/`linkRunBytes`, and `AttributedString::skip()`.
- `jam_core/utilities/jam_Hash.h:53-56` — pointer-address `Wyhash::hashInt` for interned `juce::Identifier`.
- `jam_terminal/buffers/jam_TerminalBuffer.{h,cpp}` (`.cpp:97-120, 447-481`) — added `getNumReadyRows()` (reused by `read()`), OOTB `juce::OutputStream` `writeRow()`, and `skipRowPayload()`.
- `jam_terminal/document/jam_AnsiDocument.{h,cpp}` (`.cpp:215-260, 331-410`) — added zero-alloc `setCellStarts()`, zero-alloc `isFilePath(std::string_view)` using `Chars::doubleDot`, `hasWebScheme()` using `Chars::httpAutolinkPrefix`/`httpsAutolinkPrefix`, `getTrimmedUrlRange()` using `Chars::nonAsciiStart`, and `Strings::fromView()` at JUCE API boundaries.
- `jam_terminal/document/jam_TerminalHistory.{h,cpp}` (`.cpp:8-86, 129-265`) — removed `previousLines` arrays and scratch `AnsiDocument` via `previousSibling` walk and `TerminalBuffer::skipRowPayload()`.
- `jam_terminal/document/jam_TerminalSwap.{h,cpp}` (`.cpp:75-275`) — batched `getNumWritableLines()` / `setStoredLine()` / `writeLines()` / `writeGridLine()`, fixed `OSC 133;C` fast-path condition, swapped preallocated `currentStarts`, and wrote index entries via `std::memcpy`.
- `jam_terminal/processor/jam_TerminalProcessor.cpp:78-95, 513-529, 857-873` — gated redundant `syncOutput` events without manual booleans, replaced raw `remaining[...]` with `.at()`.
- `jam_gui/widgets/jam_TextEditor.cpp:28, 1387-1411, 1449, 1578-1655, 1672-1726` — removed `viewport.setBufferedToImage(true)` and `BlockJob` name alloc, restored `hasLive()` verbatim to `HEAD`, added terminal-mode-gated tail-first `HistoryJob` jump with zero-flash `addBlock()` clear and scroll-preserving head backfill.
- `jam_vulkan/context/jam_VulkanGraphics.{h,cpp}` (`.h:65-68`, `.cpp:32-39`) — raised `primitiveRecordCapacity` to `16384` and scoped `bindlessRecordLimit { 1024 }` inside `getBindlessTextureCapacity()`.
- Doxygen updated across `jam_AttributedString.h`, `jam_Hash.h`, `jam_TerminalBuffer.h`, `jam_AnsiDocument.h`, `jam_TerminalHistory.h`, `jam_TerminalSwap.h`, `jam_VulkanGraphics.h`.

eve (2):
- `Source/EVETerminalProcessor.{h,cpp}` (`.h:369`, `.cpp:26-28, 117-125, 588`) — cached direct `Parameter<int>&` bindings in `registerEvents()` and `background` atomic reference for lock-free reads in `process()`.
- Doxygen added for `EVETerminalProcessor::background`.

### Alignment Check
- [x] BLESSED principles followed — 0 alloc, 0 staging copy, 0 temp containers, 0 manual booleans, OOTB `jam` and `juce` APIs, single owner-boundary invariants.
- [x] NAMES.md adhered — existing framework families reused (`setCellStarts`, `skipRowPayload`, `getNumReadyRows`, `writeLines`, `writeGridLine`).
- [x] MANIFESTO.md principles applied — post-Windows single-file `TerminalSwapFile` and platform TTY/clock drivers stay intact; all improvements live in shared cross-platform C++.
- [x] Final Release build (`cast cast/spell.md --no-sign`) compiles and links cleanly (exit 0, Standalone/VST/VST3/AU + macOS zip).
- [x] Doxygen warning check across all 8 modified headers reports zero doc/param warnings (`WARN_AS_ERROR=YES`).
- [ ] Full library/project doxygen XML/HTML index regeneration (`<leader>bd` in nvim) not run.

### Problems Solved
- **Active prompt race eliminated.** Restored `TextEditor::hasLive()` (`getHistoryEnd() >= closedLine`) and paired it with mode-gated tail-first `HistoryJob` loading and zero-flash `addBlock()` clear (`jam_TextEditor.cpp:1389-1390, 1589, 1650-1655`).
- **Hot-path engine throughput improved cross-platform.** Replay 1M (`seq-1m-mac-redesign-replay-report.md`): `terminal process` `125.7 ms` (`−19.0%`), `swap history lines` `164.5 ms` (`−21.6%`), `swap live lines` `0.30 ms` (`−79.9%`), `editor file links` `0.14 ms` (`−43.3%`), `user` `820.3 ms` (`−8.4%`), `dropped` `0`. Live 10M (`seq-10m-mac-redesign-report.md`): `terminal process` `−43.2%`, `swap history lines` `−32.1%`, `vulkan end frame` `−52.6%`.
- **Interactive Release verification (ARCHITECT, `macOS 27.2.1`):**
  - EVE: `1M` `0.902 s` (`98% cpu`), `10M` `8.764 s` (`99% cpu`), `100M` `1:25.78` (`17.59s user`, `67.96s system`, `99% cpu`) — down from `1:47.23`.
  - Ghostty: `100M` `1:37.90` (`79.93s system`); kitty: `100M` `1:39.15` (`81.55s system`). EVE leads Ghostty by `12.12 s` and kitty by `13.37 s`.
- **Root cause of `+33 s` macOS regression proven.** `macOS 27.2.1 (26B131)` (`xnu-13432.41.4~25`, installed `2026-11-23`) raised `devfs` character-device `write()` kernel latency to `619.4 ns/call` even on `/dev/null` (vs `277.6 ns/call` on `pipe` and `353.3 ns/call` for a full EVE PTY `write()` on `macOS Tahoe 26.5`). Across 100M line-buffered `seq` writes, that adds `~33 s` of kernel `system` time to every terminal emulator.
- **Audit sweep (10 reported).** All 7 validated findings fixed and verified (including a `High` bug in `TextEditor::addJobs()` missing `getMode() == map::EditorMode::terminal` on tail-jump). 3 PLAN-drift claims rejected because ARCHITECT's 0-rule and prompt-sync rulings superseded those earlier PLAN steps.

### State for Continuation
- Pre-existing unrelated working-tree changes remain untouched in `jam` (`jam_File.*`, `jam_RegExp*`, `jam_Format.*`, `jam_data_structures/*`, `jam_terminal.{h,cpp,mm}`, `jam_TerminalFIFO*`, `jam_TerminalTTY_posix.cpp`, `user-modules-info.md`, `patch/juce-posix-event-hook.patch`) and `eve` (`CMakeLists.txt`, `SPEC.md`).
- Untracked scratch `PLAN-*.md` and `benchmark/seq-*` files remain in `eve/` (not deleted without ARCHITECT instruction).
- Verify `isFilePath(std::string_view)` (`jam_AnsiDocument.cpp:331-344`) on Windows in the next Windows build.
- Two pre-existing Case-3 observations flagged by Engineer outside audit scope: `EVETerminalProcessor.cpp:252` (`if (auto* profiler ...)` implicit pointer check) and `jam_AttributedString.cpp:503` (`juce::String::fromUTF8` in `readText`).
- Nothing from this sprint is committed.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000` — Windows runtime test of the image preview (unchanged).

---


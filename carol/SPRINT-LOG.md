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

## Sprint: EVE and cygwinPTY Free From JUCE (Stage 8, Step 45), Audit, and Doxygen Pass ✅

**Date:** 2026-12-21
**Duration:** several sessions. The start time is not recorded.
**Scope (ARCHITECT):** `PLAN-eve-juce-free.md` (locked): remove JUCE from `eve` and `eve/cygwinPTY`, keep saved JUCE DAW sessions loading, pay the `eve` part of `DEBT-20261210T105612`, remove `MessageManagerLock` from the state save. Then the runtime reports of the cutover, then `/audit`, the doxygen pass, `/log`, commit and push.

### Agents Participated
- CONDUCTOR: the plan, the briefs, the read of each Engineer change and each finding, the runtime traces, 1 to 2 line fixes, the doxygen corrections, this log.
- Engineer: PLAN Steps 1 to 9, the `jam` fixes, the audit fixes in three batches.
- Auditor: six slices, one for each PLAN audit slice.
- Housekeeper (`caroline --mcp`): doxygen blocks, git evidence, the commits. CONDUCTOR corrected each block against the code.
- Instrumentalist (`caroline --mcp`): two verification builds, the `whatdbg` traces.

### Files Modified
jam:
- `jam_data_structures/model/jam_Model.{h,cpp}`: `setValuesFrom` flushes the pending producer writes, then writes the source values. `copyState` is `const`.
- `jam_data_structures/model/jam_Parameters.{h,cpp}`: `setValuesOnto`, protected, gives the snapshot of `copyState`.
- `jam_audio_processors/utilities/jam_AudioModel.{h,cpp}`: `const copyState`. `replaceState` redirects the tree, so each listener follows it. The page helpers are file-local. Two dead `const` overloads are deleted.
- `jam_audio_processors/view/jam_PluginEditor.{h,cpp}`: `propertiesRedirected` joins the new tree.
- `jam_gui_basics/application/jam_Application.{h,cpp}`: new. The application base with the macOS main menu and the target of the quit command.
- `jam_events/messages/jam_ApplicationBase.{h,cpp}`, `jam_events/native/jam_MessageManagerNative_mac.cpp`: the `NSApplication` loop, and `appWillTerminateByForce` for a quit that ends the process inside the loop.
- `jam_gui_basics/native/jam_MenuBar_mac.mm`, `jam_gui_basics/menus/jam_MenuBarModel.h`: `initialiseMacMainMenu`.
- `jam_graphics/fonts/{jam_Typeface.cpp,jam_Font.cpp,jam_GlyphRasterizer.{h,cpp}}`, `jam_graphics/native/jam_GlyphRasterizer_mac.mm`: synthetic bold applies only when no bold face exists.
- `jam_plugin_client/native/jam_AudioUnitWrapper.mm`: the state key is `jucePluginState`, the key of the JUCE builds.
- `jam_core/native/jam_ObjCClass_mac.h`: moved from `jam_gui_basics/native`.
- `modules.md`, `cast/jam.cast`.

eve:
- `project-info.md`, `cast/{cmake.cast,spell.md,source.cast,files.md,identifiers.md}`, `CMakeLists.txt`: the `jam.cast` blocks. No `juce.cast`.
- `Source/*`: every type is a JAM type. The state save takes a `const` snapshot with no lock.
- `cygwinPTY/*`: the manifest, the template and the sources without JUCE.
- `cygwinPTY/cast/.cast-format`: the width is a fraction. `cast` rejected the old value, so the manifest did not generate.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [ ] The state save and load off the message thread is open (State for Continuation 1).
- [x] The doxygen edits compile: the debug build of the icon trace ran after them and was clean. `doxygen` gives no warning on the changed headers.

### Problems Solved
- **Missing prompt and wrong cursor row after `ls`.** Commit `4050d18` replaced the owner call `setValuesFrom` with a direct write to the tree and a full sync. The sync copied an unflushed `lineIndex` of -1 over the live 3. The view then waited for lines that did not exist. `Model::setValuesFrom` flushes first. Trace: one history job, OSC 133 D then A. `heldLine` changed 2 times; it changed 65,415 times before the fix.
- **Cmd+Q crash, and no menu.** The loop is the `NSApplication` loop, and the forced end runs the same teardown as `main()`.
- **Bold text.** The bold face draws when it exists.
- **Audit, resolved.** The AU state key (a session of the JUCE build would load empty). Listeners lost after a state restore. A pending update that ran after the terminal processor was destroyed. The quit command had no target, so a shell exit did not close the standalone. An ambiguous overload in `Session.cpp` that does not compile on Windows. Unchecked results of the script write, the settings save and the history append. Dead overrides, dead rows, and duplicated helpers.
- **Audit, rejected with a read.** The Debug pack for END (commit `6ddd926` is ARCHITECT's ruling). The deletion of `versionNumber` (its value was wrong, and it is fixed). The `File` parameter of `Runtime` (PLAN Step 3.2). `/wd4244` and the LTO flag pair (a Windows build must prove them). The `ProjectInfo` output (each CAST project has it). The result of `setExecutePermission` (always `false` on Windows by design). The byte format of the saved state (the installed JUCE build already writes the JAM format, blob `9a823419c`).
- **Mistake owned.** An audit fix put aliases inside backticks. `cast` reads a backtick span verbatim (`cast/SPEC.md:320`). The build was clean, but the 14 shared SVG icons were not embedded and `productWebsite` held the alias name. CONDUCTOR found it by a read of the generated `CMakeLists.txt`. The rows are correct: 101 embedded resources, 87 before.
- **PLAN drift where the code is right.** 26 modules, not 27. `CAST_MODULE_PATH` and `@module-path`. `jam::Application` in Step 9.2. No detector runs in a plugin build, because `jam.cast:475` sets `JAM_LEAK_DETECTOR=0`, so the zero-leaks check of gate G4 has no source.

### State for Continuation
- **1. Ruling: state save and load on a host thread.** The wrappers call `saveState` and `loadState` on the thread of the host (`jam_PluginWrapper.cpp:172-181`). `Properties::createCopy` asserts the owner thread (`jam_Properties.cpp:1279`). The PLAN Thread Table promises a read from other threads with no lock. `SPEC.md:1084` still names the message manager lock.
- **2. Ruling: a short write to a full pty in `cygwinPTY`** (`cygwinPTY/Source/Session.cpp:24-33`). The rest of the bytes waits for the next key or resize. `SPEC.md:181-184` asks for a full drain with no wait.
- **3. Ruling: Linux.** `jam_SerialContext.h` exists for macOS and Windows only. `SPEC.md:29` lists macOS and Windows.
- Step 46 is open: the terminal scripts, a saved JUCE DAW session, the plugin validators, the DAW matrix, gates G4 to G8. ARCHITECT has not reported a run since the `lineIndex` fix.
- `cygwinPTY` and the Windows branches are not compiled. A macOS run of `cast cygwinPTY/cast/spell.md` generates the files, then fails at the compile, because the program needs `windows.h`.
- The icon trace stopped at `EVEStandaloneApp.cpp:63` with the resources in the program. During the start, worker threads give each embedded SVG to ImageIO as a raster image. ImageIO writes `could not find plugin for image source` to stderr for each one. The caller is not read yet. A look at the icons in the running app is open.
- A `whatdbg` trace stays at `whatdbg disconnect` in the `caroline` status while the local model writes the report (168 s in the last run). Do not cancel it.
- Not started: Ctrl+v in vim enters the visual block of the TextEditor (the key data is `jam/cast/gui_basics.md`). The MoltenVK `endFrame` crash on a vim exit with the status bar visible.
- `CLAUDE.md` and `SPEC.md` still describe the JUCE build.
- Doxygen: `ninja doxygen` has no target. Housekeeper ran `doxygen` with a Doxyfile that follows `~/.config/nvim/doxygen`. The XML in `docs/` is not regenerated (`<leader>bd`).
- The `jam` commit also holds the work of the parallel `ling` session: `jam_Thread`, `jam_ThreadPool`, `jam_Document.cpp`, `jam_JsonLanguageDocument.cpp`, `jam_ByteFIFO.h`, `cast/juce.cast` and header doxygen. It compiled in both builds of this sprint. This sprint did not audit it.

### Debts Paid
- `DEBT-20261210T105612`: the `eve` part only. The entry stays in `jam/DEBT.md` until `end` is done (Stage 9).

### Debts Deferred
- `DEBT-20261105T000000`: Windows runtime test of the image preview (unchanged).

---
## Sprint: Restore missing `@font-face` opening for `--mermaidClassTitle` ✅

**Date:** 2026-12-14
**Duration:** 00:10

### Agents Participated
- CONDUCTOR: found missing `@font-face {` in `Source/layout/style.css:1625` (regression from commit `bec57d8`), restored it on ARCHITECT's `/go`, verified the edit, and logged the sprint.

### Files Modified (1 total)
- `Source/layout/style.css:1625-1626` — inserted blank line and `@font-face {` before `font-family: "--mermaidClassTitle";` so `--mermaidClassTitle` and `--mermaidClassBody` parse cleanly.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Fixed EVE theme config error (`alias: reference names no key: mermaid class title` and `mermaid class body` at `/Users/jreng/.config/end/eve/theme.md:1142` and `:1144`) by restoring the dropped `@font-face {` opening in `Source/layout/style.css`.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

---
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

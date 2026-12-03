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

## Sprint: Rendering and live rows — colour emoji on Windows, cast output in UTF-8, backgrounds from the cells, the live block waits only for the closed line of OSC 133 D ✅

**Date:** 2026-11-24
**Duration:** 03:55 (05:51 to 09:46 +0700)
**Plan:** `PLAN-rendering-and-live-rows.md` (Steps 0 to 8)
**Scope (ARCHITECT):** five defects. **[1]** Emoji render monochrome on Windows. **[2]** A `cast` build prints gibberish on Windows. **[3]** The Claude Code plan dialog is stuck when it is higher than the viewport. **[4]** Block backgrounds move on scroll, with holes and trails. *"either quoted user prompt, or diff (red/green) should not stop at text length. but always full winsize width"*. **[5]** Claude Code `/tui classic` goes blank. Then *"END is in scope"*, *"NO AUDIT, until runtime proven fixed"*, `/audit`, `/log`.

### Agents Participated
- COUNSELOR — the root-cause reads, the plan, the read of each Engineer change, the filter of the audit findings, the check of the doxygen pass and its text corrections, this log.
- Pathfinder — inventories, git evidence, the doxygen pass.
- Engineer — the code of the plan steps, the runtime fixes and the audit fixes.
- Auditor (opus) — one run: 9 findings.

### Files Modified (38 total)

jam (31):
- `jam_core/text/jam_AttributedString.cpp:353` — `getCodepoint` gives a space for a `contentCodepoint` atom with codepoint 0 that is not a spacer tail. U+0000 no longer reaches the line break rules.
- `jam_core/text/jam_AttributedChar.{h,cpp}` (`.cpp:3436`) — new `hasBackground`.
- `jam_graphics/fonts/jam_GlyphArrangement.{h,cpp}` — new `getBackground`, `addBackgrounds` (`.cpp:586-654`), `setEntryAdvances` (`.cpp:131`). `getDrawRuns` builds the background runs before the glyph runs and takes `right`. `addGlyph` and `Run::matches` hold no background colour. `addBackground` is deleted. The glyphs of one multi-glyph cluster share the advances of its cells.
- `jam_graphics/fonts/jam_GlyphRasterizer.{h,cpp}` (`.cpp:383-414`, `:495-517`) — new `getImageLayer`: COLR layers become one ARGB image layer. `rasterizeEdgeTable` sends it through the one emoji path.
- `jam_graphics/jam_graphics.cpp:1`, `:7` — `#define JUCE_GRAPHICS_INCLUDE_RENDERING_HELPERS 1`, which `EdgeTableFillers` needs.
- `jam_graphics/fonts/jam_TerminalGlyph.h:341`, `:353` — the up and left arms of `drawLines` reach the corner pixel.
- `jam_style/jam_StyleCustom.{h,cpp}`, `jam_terminal/style/jam_StyleTerminal.{h,cpp}` — new virtual `setRowSpans` with an empty base. The terminal style makes the rows cover every cell.
- `jam_gui/widgets/jam_TextBlock.{h,cpp}` — `setTextRows` calls `setRowSpans`. `addRuns` takes the right edge and gives it to the rows of a line with `Id::isFilled`.
- `jam_gui/widgets/jam_TextEditor.{h,cpp}` (`.cpp:1626-1627`) — `hasLive` waits only for `Id::closedLine`.
- `jam_terminal/buffers/jam_TerminalBuffer.{h,cpp}` — per-slot `rowWidths` and `continuedRows`, `endClosedRow`, `isFilled`, `isContinued`. `writeRow` and `getNumBytes` carry `isFilled`. `prepare` gives the new width to a kept row that is not full.
- `jam_terminal/document/jam_AnsiDocument.{h,cpp}` — `addSegments` takes the tokens from `ReflowDocument::getCellSegments`, with the first segment at cell 0. New `isFilePath`, used by `addRangeLink`. `addWrappedLine` takes `Id::isFilled` of its last row.
- `jam_terminal/document/jam_TerminalHistory.{h,cpp}` — reads `isFilled`. The live root holds `Id::closedLine`.
- `jam_terminal/document/jam_TerminalSwap.{h,cpp}` (`.cpp:158`, `:168`) — a row that is not continued closes its line. A row is a wrapped row only when the line before it is not closed.
- `jam_markdown_graphics/graphics/jam_MarkdownGraphics.cpp:474`, `jam_mermaid_diagram/diagram/jam_MermaidGraphics.cpp:774` — pass `0.0f` for `right`.
- `cast/terminal.md:70`, `generated/jam_Terminal.{h,cpp}` — the row `isFilled`; the generated files come from `cast`.
- Doxygen of the headers above.

eve (5):
- `cast/cmake.cast:634`, `cygwinPtyBundle.cmake:18` — `ENCODING UTF-8` on the `cast` call. The second file is generated.
- `test/glyphs.sh` — `get_glyph` writes UTF-8 bytes, because zsh on cygwin cuts `\U` to 16 bits. `print_codepoints` counts columns.
- `Source/windows/eve-cygwinPTY v0.0.1 Windows.zip` — build output.
- `PLAN-rendering-and-live-rows.md` — new, the locked plan.

end (2):
- `cast/cmake.cast:564`, `pluginBundle.cmake:19` — `ENCODING UTF-8` on the `cast` call. The second file is generated.

`end/.project` is also modified in the tree (+337 lines). No plan step names it.

### Alignment Check
- [x] BLESSED principles followed — each new row value has one owner, `TerminalBuffer`, and the lifetime of its slot. Text, background, caret and selection read the same row spans. One emoji path.
- [x] NAMES.md adhered — every new name joins a family of the plan's inventory, or a sibling predicate.
- [x] MANIFESTO.md principles applied — no new struct, no new atomic, no allocation on the clock. The frame tells the reader one number.
- [ ] Not built after the audit fixes and the doxygen pass.
- [ ] The doxygen index is not regenerated (`<leader>bd` in jam).

### Problems Solved
- **[1] Monochrome emoji.** `rasterizeEdgeTable` accepted only an image layer. Segoe UI Emoji gives COLR `ColourLayer` items. ARCHITECT's screenshots show colour.
- **[2] Gibberish.** `cmake -P` decoded the child output as the console code page. `ENCODING UTF-8` keeps the bytes. ARCHITECT: *"cast output clean"*.
- **[3] [5] Hidden live block.** The live frame named `numHistoryRows`, but history reads only closed lines and the last stored line stays open. One scrolled row hid the live block until OSC 133 D. The frame now names the closed line of D. Not proven in a real Claude Code session.
- **[4] Backgrounds.** A background existed only for a glyph, and an erased cell gives no glyph. Each run painted its backgrounds just before its own glyphs. The backgrounds now come from the cells and paint first. The rows cover every cell. A background that reached the edge fills the content width. ARCHITECT: *"no issue with bg colour so far"*.
- **Emoji clusters.** Segoe UI Emoji shapes the family ZWJ sequence to 3 glyphs and a flag to 2. Each glyph took its own advance. The glyphs now share the cells of the cluster (`SPEC.md:833-834`).
- **Assert in END inside EVE.** A path with leading separators and no host reached `juce::File` (`juce_File.cpp:162`). `isFilePath` gives no file link for it on Windows. ARCHITECT: *"1. clean"*.
- **Audit (9).** Eight fixed, one fixed in part. The `C:/../x` test of finding 5 is rejected: it removes the links of `D:/a/../b`, and `//../x` still asserts.
- **Mistakes owned.** The doxygen run had too many symbols and ran to the 15-minute watchdog. Four of its texts did not agree with the code; they are corrected.

### State for Continuation
- Build EVE and END first. Verify the diff and the quoted prompt on scroll and resize, a long wrapped line in history, the `printf` emoji line, and `test/glyphs.sh`.
- **[3] [5]** Verify a real Claude Code plan dialog that is higher than the window, in `/tui classic` and in fullscreen. The replay of `raw.bin` does not prove it (ARCHITECT: *"i dont think it relevant to actual session"*).
- **[4]** Verify the history backgrounds after a resize on macOS.
- Known limit, from ruling M2 (*"Writer publishes closed end"*): while a wrapped line or a grid is open at the scroll edge, its rows show in neither history nor live until it closes. Read `jam_TerminalSwap.cpp:158-169`.
- Known limit: the text `C:/../x` still reaches the Debug assert of `juce::File`. Read `isFilePath` in `jam_AnsiDocument.cpp`.
- The doxygen block of `drawLines` (`jam_TerminalGlyph.h:330`) was the last item of the stopped pass. `TextBlock::addGraphics`, `setTextRows` and `addRow` have no block (`jam_TextBlock.h:56`, `:82`, `:109`).
- The END commit of this sprint is `c79470b` (2026-11-24 09:49 +0700). Read `git status` for jam and eve.
- The plan did not put the `DEBT.md` entries in its scope (CAROL.md Documentation). COUNSELOR's first form of this entry listed no debt as paid. ARCHITECT corrected it.

### Debts Paid
- `DEBT-20261117T223545` — the prompt no longer prints before `seq` finishes. ARCHITECT: *"no issue with active prompt race with seq anymore, that have been paid."* (END Sprint 110). This sprint rewrote that gate. The live block waits for the row that D closed (`jam_TerminalBuffer.cpp:364-365`, `jam_TextEditor.cpp:1625-1627`), and D scrolls every row above the cursor into history (`jam_TerminalProcessor.cpp:1224-1227`).
- `DEBT-20261115T221459` — END load, close, focus and keyboard on Windows. ARCHITECT: *"focused issues fixed"* (END Sprint 110) and *"the only debt untested is image"*. No scout run after 2026-11-13 measured load or close.

### Debts Deferred
- `DEBT-20261105T000000` — image preview, untested on Windows. ARCHITECT: *"the only debt untested is image, that's also untested on latest build on mac"*.

---

## Sprint: macOS launch abort — a line with no Id::heights uses the cell height ✅

**Date:** 2026-11-19
**Duration:** One session. The start and end times are not recorded.
**Scope (ARCHITECT):** The macOS crash stack (`std::terminate` from `juce::MessageQueue::runLoopSourceCallback`), *"regression with windows eve"*. Then *"probably related to Document changes at jam?"*. Then `/go`.

### Agents Participated
- COUNSELOR — the trace spec, the root cause from the jam diffs, the fix specification, the read of the Engineer change, this log.
- Pathfinder — the crash report, log and git evidence; the whatdbg crash trace of the Release Standalone.
- Engineer — the change in `jam_TextBlock.cpp`.

### Files Modified (1 total)
- `jam/jam_gui/widgets/jam_TextBlock.cpp:243-251` — `TextBlock::addRowHeights` reads `Id::heights` only when `line.contains (Id::heights)`. Otherwise each row takes the cell height through `juce::jmax (cellHeight, height)`. This is the contract at `jam_TextBlock.h:114`: *"A line with no `Id::heights` uses the cell height for each row."*

### Alignment Check
- [x] BLESSED principles followed — positive nesting, no bail-out guard. The fix adds no per-cell copy of the cell height to the terminal lines, because that copy would be shadow state.
- [x] NAMES.md adhered — no new name. `contains` and `get` are the owner API of `Document::Element`.
- [x] MANIFESTO.md principles applied — the data is read where it lives; nothing is copied.

### Problems Solved
- **EVE aborts at launch on macOS.** The whatdbg stderr shows `libc++abi: terminating due to uncaught exception of type std::out_of_range: Element::get: absent key heights`. The throw is at `jam_Document.h:297`.
- **Why the stack ends at `runLoopSourceCallback`.** That function is `noexcept` (`JUCE/modules/juce_events/native/juce_MessageQueue_mac.h:110`). Any throw from a message callback calls `std::terminate` there, and the frames that threw are lost.
- **Root cause.** The staged jam `Document` change deleted `Token::find` and `Element::find`, which returned `nullptr` for an absent key. `addRowHeights` moved to the throwing `get` and lost its `heights != nullptr` branch. The terminal lines have no `Id::heights` (`jam_AnsiDocument.cpp:220-222`, `:526-534`). `StyleCustom::setLineAdvances` fills only `Id::advances` (`jam_StyleCustom.cpp:126-137`). The eve Windows commits did not cause the abort.
- **The other migrated `find` sites.** The staged diff has eight more. Each one keeps its absent-key behaviour: a `get` with a default, `contains` then `get`, or a `gridStart` dereference that had no null test before either.

### State for Continuation
- Not built. Not tested by ARCHITECT. Rebuild EVE (`cast cast/spell.md`), then launch the Standalone on macOS.
- The jam working tree has a large staged and unstaged change set from other work. The fix is one hunk in `jam_TextBlock.cpp`. Read `jam_TextBlock.cpp:234-268` before acting.
- The uncommitted `JsonDocument::get` now throws on an absent key (`jam-uncommitted.diff:147`). Its callers are not checked. That throw is not the cause of this abort, because the abort message names `Element::get`.
- This log keeps more than 5 entries. The rotation did not run.

### Debts Paid
- None

### Debts Deferred
- None

---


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

## Sprint: Peer Keyboard Focus With JUCE Parity, Finder Open Lag, Audit, and Doxygen Pass ✅

**Date:** 2026-12-25
**Duration:** one session. The start time is not recorded.
**Scope (ARCHITECT):**
- *"regression with eve, finder component. trigger with ctrl+f open the menu window, but i must click to get keyboard focus"*, *"CROSSPLATFORM"*.
- *"contract: JUCE PARITY. IDENTICAL API, DROP IN REPLACEMENT. dont implement half ass. DESIGN BY /contract"*.
- *"why now opening finder there's lag, sometimes 1-2s. previously it was subsecond"*, *"build permission granted. NO REGRESSION"*.
- `/audit`, then `/log`.

### Agents Participated
- CONDUCTOR: the plan `PLAN-peer-keyboard-focus.md`, the read of each Engineer change and of each finding, the root documents, all doxygen blocks, this log.
- Engineer: Steps 1 to 6 of the plan, and the audit fixes.
- Auditor: one review of the plan, then six slices of the `/audit`.
- Housekeeper (`caroline`): module discovery and git evidence.
- Instrumentalist (`caroline`): the Debug builds and the `scout` profiles.

### Files Modified (45 total)
eve (19):
- `Source/EVEView.{h,cpp}`: `showMenu` (`EVEView.cpp:999`) opens the Finder menu in the component tree of the terminal root with `PopupMenu::Options::withParentComponent`. `invokeSink` (`:1069`) is corrected.
- `SPEC.md`, `README.md`, `CLAUDE.md`, `DEBT.md`, `PLAN-Grand-Scheme.md`, `PLAN-finder-0-tracker.md`: the text agrees with the code.
- `PLAN-peer-keyboard-focus.md`: new.
- `PLAN-finder-3-anywhere.md`, `PLAN-finder-model.md`, `PLAN-index-lane.md`: deleted, because their objectives are complete.
- `benchmark/finder-open-sample*.md`, `benchmark/finder-open-debug-sample*.md`: new. Manifests, reports and samples of the lag. The Debug report has 380 MB, over the GitHub limit, so `.gitignore` excludes it.
- `carol/SPRINT-LOG.md`: this entry. The oldest entry leaves the log, because the log keeps five entries.

jam (26):
- `jam_gui_basics/windows/jam_ComponentPeer.{h,cpp}`, `native/jam_ComponentPeer_mac.mm`, `native/jam_ComponentPeer_windows.cpp`, `components/jam_Component.{h,cpp}`: the JUCE model of the peer focus, the activation and the modal input attempt.
- `jam_gui_basics/menus/jam_PopupMenuWindow.{h,cpp}`, `mouse/jam_MouseInputSource.h`: audit fixes and doxygen.
- `jam_core/threads/jam_ThreadPoolJobs.h`, `jam_core/document/jam_Document.{h,cpp}`, `jam_core/document/jam_DirectoryDocument.cpp`: the lag.
- `jam_core/threads/jam_ChildProcess.{h,cpp}`, `jam_core/native/jam_ChildProcess_{posix,windows}.cpp`, `jam_core/native/jam_RangedDirectoryIterator_windows.cpp`, `jam_core/xml/jam_Xml.cpp`, `jam_finder/finder/jam_FinderIndex.{h,cpp}`, `jam_fuzzy/finder/jam_FuzzyFinder.cpp`, `jam_markdown_graphics/document/jam_DocumentLoader.cpp`: audit fixes.
- `cast/data_structures.md`, `generated/jam_DataStructures.{h,cpp}`: the duplicate `view` row is deleted.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] The Debug build after the last change has no error and no warning (46 of 46 steps). The four formats linked (Standalone, VST, VST3, AU).
- [x] The doxygen target gives no warning for the headers of this sprint.

### Problems Solved
- **The Finder needed a click for the keyboard focus.** JAM commit `0608a1a62` added the JUCE check `peer->isFocused()` to `Component::grabKeyboardFocus`, but JAM had no peer focus model. Now one value tells which macOS peer has the focus, and Windows asks the system. The Finder menu is a child of the terminal root, so its window stays the key window.
- **The Finder opened with a lag of 1 to 2 s.** JAM commit `34ff787aa` counted the unfinished jobs over the whole job map at each add and each removal, so the cost was quadratic. `ThreadPoolJobs::unfinishedRows` replaces the count. `DirectoryDocument::read` no longer decodes the cached paths one code point at a time. In Debug, for three opens on the home directory, `handleAsyncUpdate` went from 35,164 ms to 1,814 ms on the message thread, and `CacheJob::runJob` from 2,009 ms to 169 ms.
- **The linker reported a duplicate symbol `Id::view`.** The row was in two tables of JAM.
- **A callback could delete a component during a change of its bounds, focus or visibility.** `Component` now keeps its UUID and tests it after each virtual call.
- **Audit.** Each finding with a contract clause is fixed. Rejected after a read: A4, A5, C6, D8, D "Needs 3", F item 3, the `reinterpret_cast` at `jam_RangedDirectoryIterator_windows.cpp:47`, and each finding that is only a line count.
- **The JAM working tree also holds the JSON work of a parallel session:** `jam_JsonDocument`, `jam_JsonWriter`, `jam_JsonFilterResults`, `cast/core.md`, `generated/jam_Core`. This sprint did not change or audit it. The 11 doxygen warnings of the target are in `jam_JsonFilterResults.h` and `jam_JsonWriter.h`.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000`: Windows build and runtime test. It now includes the keyboard focus. The changes in the Windows files of this sprint are not compiled.

---
## Sprint: Visual Shape Row in the Terminal Tree ✅

**Date:** 2026-12-23
**Duration:** one session
**Scope:** the `eve` part of `end` Sprint 120. ARCHITECT: *"both lane must work IDENTICALLY. SSOT. eve standalone is eve's. eve hosted at end, is end's"*.

### Agents Participated
- CONDUCTOR: validated the change, corrected `SPEC.md`, logged the sprint.
- Engineer: implemented the row.
- Auditor: the `TextEditor` and key path slices of `end` Sprint 120.
- Housekeeper and Instrumentalist (`caroline`): git evidence and the Debug build.

### Files Modified (3 plus this log)
- `Source/layout/parameters.md` — the `visualMode` row.
- `SPEC.md` — the rule for a repeated shape key, `numRepeats`, and the status bar in the `open` mode.
- `CMakeLists.txt` — generated by `cast`.
- `carol/SPRINT-LOG.md` — this entry. The oldest entry leaves the log, because the log keeps five entries.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [ ] ARCHITECT's runtime test of the mode keys is open.

### Problems Solved
- **The host and the standalone set the visual shape in two ways.** Both now write the `visualMode` row. EVE's own keys write it in the standalone. END's commands write it when END hosts EVE.
- **Checks.** The Debug build gives no error and no warning.

### State for Continuation
- The prefix rows of the standalone work only in the terminal mode. The prefix of END works in each mode.
- A repeated shape key goes back to the default mode. A host write of the same shape changes nothing (`SPEC.md`).

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint: Winsize on the Alternate Screen, Display Sans, Off-Thread Markdown Load, Third Audit, and Doxygen Pass ✅

**Date:** 2026-12-23
**Duration:** one session, from 2026-12-22 to 2026-12-23. The start time is not recorded.
**Scope (ARCHITECT):**
- *"[1] The MoltenVK endFrame crash on vim exit is not traced. The restored fence wait can be its fix. fix this [2] i think there's wrong logic on winsize when switching from alternate screen to normal."*
- *"ensure Display family we're using are the latest, get from dev/fonts/ - swap font for markdown default to Diplay sans - fix this: there's a noticeable lag rendering markdown especially with large loc. ~500ms-1s until fully rendered"*
- *"[] /audit [] fix audit findings, design by /contract [] build hygiene [] comprehensive doxygen pass, but not with housekeeper. i want YOU, CONDUCTOR to do it. [...] [] update PLAN/TODO jam-clean-room-juce [] /log commit and push"*

### Agents Participated
- CONDUCTOR: the briefs, the read of each Engineer change and of each finding, 1 to 2 line fixes, the root documents, the JAM plan and tracker, all doxygen blocks, this log.
- Engineer: the winsize change, `DocumentLoader`, the font files and the font rows, and the audit fixes in two groups (loader; view).
- Auditor: three slices of the `/audit` (loader and preview; view and winsize; fonts and documents). The first run stopped, because each call to the `ling` MCP server got no answer. The second run used reads and `saw` only.
- Housekeeper (`caroline --mcp`): git evidence and the commits.
- Instrumentalist (`caroline --mcp`): the Debug builds.

### Files Modified (31 total)
eve (14):
- `Source/EVEView.{h,cpp}`: `documentLoader` loads the `markdownFile` row. `addMarkdown` shows the finished load. `clearEphemerals` holds the one order of removal of the components and their styles. `invokeSink` tests the sink one time.
- `Source/layout/style.css`: the `--text*` and `--textMono*` faces are Display Sans and Display Sans Mono. `--Markdown--codeFontId` names `--textMono`.
- `Source/fonts/DisplaySans{Book,Medium,Bold}.ttf`, `Source/fonts/DisplaySansMono{Book,Medium,Bold}.ttf`: new.
- `project-info.md`, `CMakeLists.txt` (generated), `SPEC.md`, `CLAUDE.md`: the text agrees with the code.
- `carol/SPRINT-LOG.md`.

jam (17):
- `jam_markdown_graphics/document/jam_DocumentLoader.{h,cpp}` (new), `jam_markdown_graphics/jam_markdown_graphics.{h,cpp}`: one object reads and parses a file on a worker thread, for the finder preview and for the markdown panel.
- `jam_markdown_graphics/component/jam_FilePreviewComponent.{h,cpp}`: the component no longer reads files.
- `jam_finder/finder/jam_PreviewPane.{h,cpp}`: the pane uses `DocumentLoader` in place of its own jobs.
- `jam_markdown/document/jam_MarkdownDocument.{h,cpp}`: `getDocuments` returns the documents with the validation result, and stops between two slices when its caller exits.
- `jam_core/threads/jam_ThreadPoolJobs.h`: a finished job does not hold back a waiting job.
- `jam_gui_basics/widgets/jam_TextEditor.{h,cpp}`: the alternate screen does not change the winsize. The winsize takes its width from the terminal area.
- `jam_gui_basics/layout/jam_Viewport.cpp`: `getWheelAxisDelta`.
- `PLAN-jam-clean-room-juce.md`, `TODO-jam-clean-room-juce.md`, `modules.md`: state of Stage 8, and the module row.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] The Debug build after the last code change has 0 errors and 0 warnings. The four formats linked (Standalone, VST, VST3, AU).
- [x] The doxygen target of JAM and EVE prints no warning.
- [ ] No Release build ran. CONDUCTOR did not run EVE after these changes, and did not measure the markdown lag again.

### Problems Solved
- **MoltenVK `endFrame` crash on a vim exit** (item 3 of the last entry). The cause was an open command encoder without a render pass: the geometry cache ended the pass and did not always start it again. `jam` `0e07d4861` already holds the correction (`jam_VulkanGeometryCache.h`, the pass always resumes). The proof is a read of the MoltenVK 1.4.1 source against the stack of ARCHITECT. The crash was not made again at runtime.
- **Winsize on the alternate screen.** The event of `Id::alternateScreen` wrote a new winsize, because the width depended on the visible scroll bar. Each entry and each exit of a TUI program thus sent a resize to the program and to the shell. The scroll bar now always takes its width, and the event writes no winsize.
- **Display fonts.** All bundled faces are equal to the latest builds in `dev/display-fonts`. `dev/fonts` holds older files.
- **Markdown font.** The default is Display Sans, and Display Sans Mono for code. The Display Serif faces stay in the bundle for a theme on disk.
- **Lag of a long markdown file.** The view read and parsed the whole file on the message thread. `DocumentLoader` does it on a worker thread. The old view stays until the documents arrive, and the editor lays out 32 lines in each message.
- **Third `/audit`.** 21 findings, all resolved:
  - `ThreadPoolJobs`: when the message thread removed a finished job before its worker returned, the next job never started. The preview or the panel then loaded nothing until its owner closed.
  - A replaced or closed load now stops between two slices. An invalid text is parsed one time, not two times.
  - The worker has a stack of 8 MiB, because the markdown parser calls itself for each nested block.
  - A cut preview ends at a complete line, so a cut character or a cut table row does not hide the preview.
  - Markdown code used Display Mono, and no row read the `--textMono` faces.
  - `SPEC.md` and `CLAUDE.md`: the statements about the loader, the winsize, the fonts and the focus are corrected to the code.

### State for Continuation
- **1.** The runtime test of `PLAN-terminal-prefix-keys.md` (`## Tests`, line 343) is open. The keys `escape` and `i` of the finder modes are not tested with a real keyboard.
- **2.** `PLAN-eve-juce-free.md` Step 46 is open: a saved JUCE DAW session, the plugin validators, the DAW matrix, gates G4 to G8. After the report, check the Step 46 line in `jam/TODO-jam-clean-room-juce.md`.
- **3.** The theme on disk wins over the new font default. `~/.config/end/eve/theme.md` (Release) has the Display Serif rows (`:962-976`). `~/.config/dev/eve/theme.md` (Debug) has the Display Sans rows, but it was written before the change of the markdown code font. Delete the file to get the new default.
- **4.** No Windows build ran. The Windows branches of F114, F121, F192, F195, F209, F210, F214, F224, F232 and F239 are correct by read only. The archive in `Source/windows` is dated 2026-11-24, and the build on Windows replaces it.
- **5.** `~/.config/end/eve/display.md` has the old `## keys` table without the column `layer`, and its version is equal to the default. A Release build reports it until the file is deleted.
- **6.** The installed AU, VST and VST3 are older than the fixes of the last two entries. Restart a host before a test of a new build.
- **7.** `~DocumentLoader` waits for a running load. A markdown load stops between two slices, but it cannot stop during the first parse of the whole text.
- **8.** `jam/TODO-jam-clean-room-juce.md` keeps the off-thread VBlank pipeline open. It needs a new plan.
- **9.** Under END, the prefix layer has its own rows in `keys.md`, and `end` is not changed (Stage 9).
- **10.** The `ling` MCP server gave no answer to the three Auditors for 14 minutes. Its processes were idle, so the server waited and did not compute. The cause is not traced.
- **11.** A future host can use the finder for other lists, for example a picker of nvim through the terminal protocol. The component contract is ready. The host is not built.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000`: Windows runtime test of the image preview (unchanged).

---

## Sprint: Message-Thread State, TERMINAL Prefix Keys, Adversary Audit, Finder Modes, and Doxygen Pass ✅

**Date:** 2026-12-22
**Duration:** several sessions. The start time is not recorded.
**Scope (ARCHITECT):** `PLAN-terminal-prefix-keys.md` (locked, 14 steps). Then `/adversary` on this sprint and the sprint before it, and the correction of its findings. Then the runtime reports of the finder and of the config error. Then: *"[] /audit [] fix audit findings, design by /contract [] build hygiene [] comprehensive doxygen pass, but not with housekeeper. i want YOU, CONDUCTOR to do it. [...] [] update PLAN/TODO jam-clean-room-juce [] /log commit and push"*

### Agents Participated
- CONDUCTOR: the plan, the briefs, the read of each Engineer change and of each finding, 1 to 2 line fixes, the root documents, the JAM plan and tracker, all doxygen blocks of the last pass, this log.
- Engineer: PLAN Steps 1 to 14, the adversary fixes, the runtime fixes, and the audit fixes in three groups (Vulkan; updater, layout and markdown; finder).
- Auditor: one pre-plan review, the adversary slices, and the post-code slices of the last `/audit`.
- ORACLE (adversary session): findings F1 to F315. CONDUCTOR added C1 and C2 in the resolving session.
- Housekeeper (`caroline --mcp`): git evidence and the commits. In the adversary session, also drafts of doxygen blocks.
- Instrumentalist (`caroline --mcp`): Debug and Release builds, `whatdbg` traces, one `scout` profile.

### Files Modified (325 total)
eve (51):
- `CLAUDE.md`, `README.md`, `SPEC.md`, `DEBT.md`, `PLAN-eve-juce-free.md`, `PLAN-finder-0-tracker.md`, `PLAN-terminal-prefix-keys.md`: the text agrees with the code. Two SPEC statements about the finder are corrected to the code.
- `project-info.md`, `cast/{cmake.cast,files.md,identifiers.md,signing.cast,spell.md}`: rows without a reader removed; property lists, bundle identifier, version resource.
- `Source/{EVEProcessor,EVETerminalProcessor,EVEView,ShellIntegration,TerminalMemoryTTY}.{h,cpp}`, `Source/EVEStandaloneApp.cpp`: state on the message thread, key defaults from tables, finder modes, class documentation.
- `Source/layout/{component,default-eve,parameters}.md`, `Source/shell/bash_integration.bash`: key rows with the column `layer`, finder mode rows, shell hooks.
- `cygwinPTY/*`: a short write runs again on the message thread. `cygwinPTY/cast/.cast-format` is deleted.
- `CMakeLists.txt`, `{AU,Plugin,Standalone}-Info.plist`, `EVE.rc`, `moduleinfo.json`, `Source/generated/*`: generated by `cast`.
- `benchmark/preview-markdown-sample{,-samples,-report}.md`: `scout` manifest of a markdown preview in the finder, and its output.
- `carol/SPRINT-LOG.md`.

jam (274):
- `PLAN-jam-clean-room-juce.md`, `TODO-jam-clean-room-juce.md`: state of Steps 41, 45 and 46. The text of `GeometryKey` in Step 41 item 5 now says exact keys, not quantized buckets.
- `modules.md`, `cast/{code.cast,jam.cast,core.md,finder.md,graphics.md,gui_basics.md,markdown.md,mermaid.md,spell.md}`, `generated/*`: module rows, plugin and bundle blocks, the `textEditorKeys` table, table texts.
- `jam_events`: `callAsync` and `callSync` report a function that cannot run. A lock-free queue holds the triggered `AsyncUpdater` objects. The Linux loop has its own file.
- `jam_audio_processors`, `jam_plugin_client`: the wrapper moves each host save and load to the message thread. The AAX chunk is saved one time for each thread. VST2 gesture callbacks. One Objective-C view factory name for each plugin. One plugin metadata object.
- `jam_gui_basics`: `CommandManager` owns the merge of default rows and config rows. The Windows `StyleWindow` moved to `native/`.
- `jam_vulkan`, `jam_graphics`: one frame path with a fence wait after the present. Exact `GeometryKey`. One transparency stack for each `Recording`. `VulkanFrameSlot`, `VulkanFramePacket`, `VBlankDevice` and `GraphicsProcessor` are deleted. Synthetic bold and the Windows glyph rasterizer backend.
- `jam_finder`, `jam_fuzzy`: finder modes from the host, sourced lists, the hidden filter in the walk, preview documents from a snapshot.
- `jam_markdown`, `jam_markdown_graphics`: the writer keeps references, code spans and link titles. A preview message lays out 32 lines.
- `jam_core`, `jam_data_structures`, `jam_document`, `jam_dsp`, `jam_audio_devices`, `jam_audio_formats`, `jam_audio_utils`, `jam_gui_extra`, `jam_js`, `jam_midi_ci`, `jam_osc`, `jam_pdf`, `jam_terminal`, `jam_tui`, `jam_video`: FIFO bodies in one `.cpp`, thread and pool lifetime, deflate codec, use sites, and header documentation.

Outside the two repositories, not committed by this sprint:
- `archetype/{plugin,plugin-only}/init.cast` (not a git repository) and `sandbox/{archetype-plugin,archetype-plugin-only}/cast/spell.md`: new form of the `bundle` block.
- `sandbox/engineer/{cast/cmake.cast,project-info.md}`: `CAST_MODULE_PATH`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [x] The Debug build after the last doxygen edit has 0 errors and 0 warnings. The four formats linked (Standalone, VST, VST3, AU).
- [x] The doxygen target of JAM and EVE prints no warning.
- [ ] No Release build ran after the finder, search bar, config, finder mode and audit fixes.

### Problems Solved
- **State save on a host thread** (item 1 of the last entry). The wrapper runs each save and each load on the message thread. `jam::Properties` keeps the contract of a value tree: message thread only. Raw parameter values stay readable from any thread.
- **Short write to a full pty** (item 2 of the last entry). `Session` triggers its update again until all bytes are written.
- **ImageIO error at launch.** The image loader asks `ImageFileFormat::findImageFormatForStream` before it gives bytes to ImageIO. An SVG does not reach ImageIO.
- **`ctrl+v` in a TUI program.** In TERMINAL mode the key goes to the program. The prefix layer opens NORMAL (`escape`), VISUAL (`v`), V-LINE (`V`) and V-BLOCK (`ctrl+v`). The rows come from one table, and `display.md` overrides each one.
- **Adversary audit.** F1 to F315, C1 and C2 are resolved. Rejected with a read: F5, F6, F186, F191, F200, F211, F227, F228, F249.
- **Blank finder window, and the `endRenderPass` stack.** The geometry cache closed the render pass and did not always open it again. It now ends the pass, adds the geometry, then always resumes the pass. A list item that starts with a colon also stopped the preview parse.
- **Slow search bar.** An adversary fix (F57) made each wake of the message loop visit every live updater. The queue of triggered updaters replaces that list. The longest layout of one preview block falls from 31.6 ms to 7.6 ms, and the total layout falls from 289.9 ms to 104 ms (Release profile).
- **Config error at each start.** The saved state of the standalone put the old message back, and the default writer dropped headings without text. The message now comes from the config files. The written default parses. The disk file always wins.
- **Finder modes.** The finder opens in the fuzzy mode. `escape` goes to the finder mode, `i` goes back, and a second `escape` closes. `cmd+w` has no finder row. The component names no mode: the host gives the pane of each mode.
- **Last `/audit`.** Vulkan: the fence wait after the present, a swapchain that `resize()` marks stale, cache keys that hold the stroke, joint, end cap and dash, and the correct render pass inside a transparency layer. Updater: an atomic take, and an autorelease pool for each dispatch. Markdown: shared cell text and column widths. Finder: the hidden filter in the walk, and a snapshot of the folder documents. Rejected: the deletion of the `dismiss` command.
- **Doxygen pass.** CONDUCTOR wrote it in eight batches: why, when, how, thread rules, and an example for each class. Text that described JAM by its JUCE history is removed. JUCE names stay only in interop code and in alias descriptions.

### State for Continuation
- **1.** The runtime test of `PLAN-terminal-prefix-keys.md` (`## Tests`, line 343) is open. The keys `escape` and `i` of the finder modes are not tested with a real keyboard.
- **2.** `PLAN-eve-juce-free.md` Step 46 is open: a saved JUCE DAW session, the plugin validators, the DAW matrix, gates G4 to G8. After the report, check the Step 46 line in `jam/TODO-jam-clean-room-juce.md`.
- **3.** The MoltenVK `endFrame` crash on a vim exit with the status bar visible is not traced. The fence wait after the present is a candidate cause.
- **4.** No Windows build ran. The Windows branches of F114, F121, F192, F195, F209, F210, F214, F224, F232 and F239 are correct by read only. The archive in `Source/windows` is dated 2026-11-24, and the build on Windows replaces it.
- **5.** `~/.config/end/eve/display.md` has the old `## keys` table without the column `layer`, and its version is equal to the default. A Release build reports it until the file is deleted.
- **6.** The installed AU, VST and VST3 are from the Release build before the fixes of the finder, the config and the last `/audit`. Restart a host before a test of a new build.
- **7.** `~PreviewPane` waits for a running parse. A finder that closes during a parse holds the message thread for the rest of that parse.
- **8.** `jam/TODO-jam-clean-room-juce.md` keeps the off-thread VBlank pipeline open. It needs a new plan.
- **9.** Under END, the prefix layer has its own rows in `keys.md`, and `end` is not changed (Stage 9).
- **10.** The `jam` commit also holds work of a parallel session: `jam_core/native/jam_Network_mac.mm` and `jam_events/native/jam_MountedVolumeListChangeDetector_mac.mm`. Both compile in the last build. This sprint did not audit them.
- **11.** A future host can use the finder for other lists, for example a picker of nvim through the terminal protocol. The component contract is ready. The host is not built.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261105T000000`: Windows runtime test of the image preview (unchanged).

---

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

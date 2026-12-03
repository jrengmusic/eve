# PLAN: finder-model

**RFC:** none — objective from ARCHITECT prompt
**Date:** 2026-12-03
**BLESSED Compliance:** verified
**Language Constraints:** C++17 / JUCE 8.0.17 / JAM (jam_core, jam_finder, jam_fuzzy, jam_style, jam_gui, jam_terminal), EVE, EVE shell clients (zsh, PowerShell)

## Context

ARCHITECT's runtime report and rulings, verbatim:

- *"panes still closed to each other why there is no padding at all? the inner L/R padding too much, should just 4px max. why only L/R? not reduced()?"*
- *"just moving selection from one item to another could block UI"*; *"esc to close, spinning again for couple of seconds"*; *"this is garbage. dont fix the symptoms, fix the cause. fix the design. design by /contract"*
- *"item selection highlight is stateful, a Model parameter, that parameter change should not trigger rebuild"*; *"smells like no parameter callback even wired"*
- *"learn the pattern of Model::Component with attachment ... objects are dumb, objects are STATELESS. state machine is SSOT hence being attached to its parent."*
- *"temporary containers - duplicate containers - hardcode magic strings"*; *"probably the whole past sprint is garbage, ignoring /contract, ignoring codebase established pattern"*
- Scope (AskUserQuestion): *"All of Steps 1–12"* of `PLAN-finder-3-anywhere.md`.
- *"if getPanePadding is method that we need for component, while getMetrics is internal Style-CSS contract"*; *"end's pane padding is correct"*.
- Index: *"Finder created, stream index ... must be instantenous"*; *"next call will rebuild undestructively the fresh index ... without destroying cache"*; *"new index swap the cache, repaint"*; *"all event driven - never wait - never block message thread - never fail"*; ruling *"Stream chunk snapshots"*.
- Pane gap: the only compliant value is 4 (same as the inner padding). A value from another project is not evidence for EVE's data set (conductor.md, Working-example precedence).

Evidence of the faults:

- whatdbg pause (20 s after start at home): message thread in `FinderIndex::handleAsyncUpdate` → `ThreadPoolJobs::removeJob` → `juce::ThreadPool::removeJob` → `Array::contains` under the pool lock (`jam_FinderIndex.cpp:465`, `jam_ThreadPoolJobs.h:44`, `juce_ThreadPool.cpp:257-259`).
- @Auditor (finder-3 sprint audit, 55 findings). CONDUCTOR read-validated findings 1–4, 6, 8, 15, 16, 22, 27–29, 35, 45, 48, 51 and the exemplars below. Each other finding is read-validated at the start of its step (Design by Contract Filter); a read that contradicts it rejects it.

## Overview

Rebuild the finder on the codebase's Model pattern. FinderComponent is already an `OwnerComponent` (through `MatrixComponent`) whose `state` is the finder node: it creates the finder parameters on that node, holds one `ParameterAttachment` per reaction, and tells its attached panes and its worker FinderIndex. No object listens to the model root; no pane or worker holds a copy of a Model value. The index streams immutable chunk snapshots and publishes through a count parameter. Pane geometry comes only through the LookAndFeel (`getPanePadding`, `getPaneBorderSize`) from CSS metrics. Every validated audit finding in the Steps 1–12 artifacts is resolved.

## Language / Framework Constraints

- One object, one translation unit; templates and `constexpr` in headers (CODING.md placement table).
- Submodule files include nothing; new files are listed through the `jam_core` include table of `user-modules-info.md` (Housekeeper) — never by hand in `jam_core.h`/`.cpp` (CAST regenerates them, `jam/cast/spell.md:173`, `:4083-4091`).
- Ignore LSP errors. The compiler is the truth.

## Framework Inventory

### 1. API

| Need | API | Source | Step |
|---|---|---|---|
| Bind a component to its node | `jam::Model::Component<Derived> (parentState, type, uuid)` / `(existingState)` | `jam_Model.h:143-197` | 5 |
| Create a state value | `model.createAndAddParameter<jam::Parameter<T>> (state, id, default)`; text: `jam::ParameterText` | `jam_OwnedComponent.cpp:36-37`; `jam_ModelLayout.cpp:23` | 4, 5 |
| React to one value | `jam::Model::ParameterAttachment (parameter, callback)` + `sendInitialUpdate()` | `jam_Model.h:252-288`; `jam_CollapsibleSectionBase.h:85-105` | 4–7 |
| Read / write a parameter | `model.getParameter<T> (tag, id)`, `model.storeValue (tag, id, value)` | `jam_Model.h:1001-1012`, `:1027` | 4–7, 9 |
| Count row (event lane) | `storeValue (tag, Id::numX, getValue() + 1)` | `EVETerminalProcessor.cpp:191-196`; row `parameters.md:45-47` | 4 |
| Owner tells a child | `OwnerComponent::get (uuid)` | `jam_OwnerComponent.cpp:58-62` | 5 |
| Job slot | `jam::ThreadPoolJobs<JobType>` | `jam_ThreadPoolJobs.h` | 1, 4, 7 |
| Swap write | `jam::Document::writeSwapFile` → `juce::Result` | `jam_Document.cpp:1471-1495` | 4 |
| Argument scan | `TerminalITerm2Decoder::forEachArgument` | `jam_TerminalProcessor.cpp:1237-1241` | 9, 10 |
| Key lookup | `jam::HashMap<std::string_view, …>` | `jam_TerminalProcessor.cpp:1250-1255` | 9, 10 |
| LookAndFeel metric | `StyleManager::getMetrics<int> (getStyleSheet(), id)` | `jam_StyleManager.h:144-155`; `ENDLookAndFeel.cpp:154-157` | 8 |
| ListBox row reuse | `refreshComponentForRow` updates `existingComponentToUpdate` | `juce_FileListComponent.cpp:266-281` | 6 |

### 2. Pattern usage

| Pattern | Exemplar | Step |
|---|---|---|
| Component state = parameters on its own node; listener on own `state` only | `jam_OwnerComponent.cpp:12-14` | 5 |
| Owner chain: FinderComponent → `MatrixComponent` → `OwnerComponent` → `OwnedComponent` → `Model::Component`; panes are `PaneComponent` → `OwnedComponent`, attached by the owner | `jam_FinderComponent.cpp:5`; `jam_MatrixComponent.h:22`; `jam_OwnerComponent.h:18-19`; `jam_OwnedComponent.h:16-18`; `jam_PaneComponent.h:19`; `jam_OwnerComponent.cpp:34-44` | 5 |
| Owner tells children and workers | `jam_OwnerComponent.cpp:58-62`; MANIFESTO E "Orchestrator → owns Workers, listens to Model change notifications, tells workers to calculate" | 4–7 |
| Adopt existing value as default on re-bind | `jam_OwnerComponent.cpp:23-24`; `jam_PaneEdge.cpp:20-21` | 5 |
| One attachment per parameter, `sendInitialUpdate` | `jam_CollapsibleSectionBase.h:87-105`, `:249-257` | 5–7 |
| Install each finished row as its own state update | `ling/Source/Processor.cpp:1378-1385` | 4 |
| Component asks the LookAndFeel for its geometry | `end/Source/ui/EditorView.cpp:61-69`; `ENDLookAndFeel.cpp:447-459` | 8 |
| Gap row in CSS `.metrics` | `end/Source/config/theme/gfx/style.css:914` | 8 |
| Read side of a byte lane | `EVETerminalProcessor::applyToLane` (`:302-322`) | 9 |

### 3. Names

| Family | Members | Step |
|---|---|---|
| Count rows | `numCommands`, `numFinderRequests`, `numPrompts`, `numGridEvents` (`parameters.md:45-51`) → `numFinderSnapshots` | 4 |
| Job slot | `setJob`, `removeJob`, `removeAllJobs`, `getFinishedRows`, `jobs`, `nextJobs`, `finishingJobs` → `pendingRows` | 1 |
| LookAndFeel pane geometry | `getPanePadding`, `getPaneBorderSize`, `getSearchBarPadding` → `getSearchPaneHeight` | 8 |
| CAST id rows | `jam/cast/finder.md` `@id` rows (`hidden`, `follow`) | 3 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "No bail-out guards" | positive nesting; result returns | `Index.cpp:69-84` |
| "No `==` / `!=` on strings" | `HashMap` dispatch | `jam_TerminalProcessor.cpp:1250` |
| "Consume the event payload" | one attachment per parameter | `jam_MessageOverlay.cpp:123-133` |
| "No non-owning naked pointers as members" | pool injected at call site | `jam_ThreadPoolJobs.h:18-80` |

### 5. Absence

| Need | Query | Result |
|---|---|---|
| Finder parameters | `saw find createAndAddParameter\|ParameterAttachment jam/jam_finder` | 0 (Auditor M1) |
| `--PaneComponent--padding` row in EVE | `saw find PaneComponent--padding` (`dev/**/*.css`) | only END (`style.css:914`) |
| Selection-only repaint path | `jam_DirectoryListComponent.cpp:156-164` | always a new `ItemComponent` |

## Validation Gate

Each step is validated by CONDUCTOR before proceeding to the next — against MANIFESTO.md (BLESSED), NAMES.md, ~/.carol/CODING.md, and the locked PLAN decisions (no deviation, no scope drift). @Auditor runs ONCE — never per step — after ARCHITECT's runtime report (or at once after the final code step under explicit `no gate`). At the start of each step, CONDUCTOR reads every cited file:line of the step's audit findings; a finding that the read contradicts is rejected and reported.

## Steps

### Step 1: Job slot bounds the pool
**Scope:** `jam/jam_core/concurrency/jam_ThreadPoolJobs.h`; `jam/jam_core/document/jam_Document.h:1196-1200`; `jam_ListDocuments.cpp`, `jam_DirectoryDocument.cpp` (slash literals).
**Action:**
1. `ThreadPoolJobs` keeps rows that the pool cannot start yet in `pendingRows`. `setJob` adds a job to the pool only while `jobs in pool < pool.getNumThreads()`; `removeJob` starts the next pending row. `size`, `isEmpty`, `moveJobToFront` include pending rows. (Evidence: the unbounded queue made each `ThreadPool::removeJob` scan O(queue) under the lock.)
2. `isStamped` tests the hash and the version that `addStamp` writes, with a null test (findings 10, 35).
3. `'/'` literals → `Chars::slash` (finding 26).
**Inventory:** API "Job slot"; Names "Job slot".
**Validation:** no wait outside `removeAllJobs`; pool holds at most `getNumThreads()` jobs of one slot; ling compiles unchanged.

### Step 2: Chunk snapshots
**Scope:** `jam/jam_core/document/jam_ListDocuments.{h,cpp}`.
**Action:** `ListDocuments` becomes a `class` (finding 34) of immutable chunks shared by `std::shared_ptr<const …>`. A chunk holds a fixed count of folder documents (named constant). A new snapshot copies chunk handles only and appends one new chunk; no snapshot copies document handles, line arrays or the folder map of a full chunk (finding 6, ruling "Stream chunk snapshots").
**Inventory:** Pattern "Install each finished row as its own state update".
**Validation:** the snapshot constructor cost is O(chunks); readers (`getLine`, `isFolder`, `findLine`, `applyToChildren`, `applyToDescendants`) keep their signatures.

### Step 3: CAST rows for the finder vocabulary
**Scope:** `jam/cast/finder.md`; `jam/cast/core.md` if a shared id is needed.
**Action:** add `@id` rows for the walker words (`file`, `follow`, `hidden`, separator), the default skip names, the scheme words (`default`, `path`, `history`), the markdown preview extension, the count row `numFinderSnapshots`, and a request table that maps each protocol key (`scheme`, `walker`, `walkerSkip`, `query`, `expect`, `multi`, `history`, `sink`, `dir`, `source`) to its `Id::` (findings 7, 14, 32).
**Inventory:** Names "CAST id rows".
**Validation:** every literal of findings 7, 14, 32 has a generated source; no literal remains in C++.

### Step 4: FinderIndex is a worker that the owner tells
**Scope:** `jam/jam_finder/finder/jam_FinderIndex.{h,cpp}`.
**Action:**
1. FinderIndex owns no node, creates no parameter, holds no attachment and no listener (findings 1, 5). Its tell API is the one the owner calls: set the root of a walk, set a source command, set the fuzzy items and pattern (replaces `getFuzzyFinder` and `hasFolder`, findings 11, 12). FinderComponent calls it from its `directory` and `source` attachments (Step 5), so the walk starts when the Finder is called (ARCHITECT: *"Finder created, stream index"*), not on each `cwd`.
2. Jobs take the root, walker rules and skip names as constructor inputs; no job reads an owner member (finding 3). `generation` stays (supersede across rows after a root change).
3. Each finished folder is installed into the building snapshot (Step 2). A publish happens when a chunk fills or the walk ends, and is one `storeValue` of the finder node's `numFinderSnapshots` count parameter, in the `numCommands` form — no `sendPropertyChangeMessage`; the cache-miss path publishes through the same call (findings 2, 4).
4. `SwapJob` writes only through `Document::writeSwapFile` and asserts its `Result`; no second document (findings 8, 9).
5. The history folder is created in the constructor (finding 13).
**Inventory:** API "Count row", "Swap write", "Job slot"; Pattern "Owner tells children and workers".
**Validation:** zero `addListener`, zero `ParameterAttachment`, zero `sendPropertyChangeMessage` in FinderIndex; no message-thread wait; published snapshots never change.

### Step 5: FinderComponent owns the finder state and tells its panes
**Scope:** `jam/jam_finder/finder/jam_FinderComponent.{h,cpp}`, `jam_SearchPane.{h,cpp}`, `jam_ListPane.{h,cpp}`, `jam_finder.h/.cpp`.
**Action:**
1. FinderComponent is already an `OwnerComponent` through `MatrixComponent` (`jam_MatrixComponent.h:22`, `jam_OwnerComponent.h:18-19`), and its `state` is the finder node. In its constructor it creates the finder parameters on `state` with `createAndAddParameter`, adopting an existing value as the default (`jam_OwnerComponent.cpp:12-13`, `:23-24`): the Step 3 rows plus `query`, `mode`, `defaultMode`, `path`, `directory`, `source`, `status`, `key`, `selection`, `selectedLines`, `numFinderSnapshots`.
2. FinderComponent holds one `ParameterAttachment` per reaction, with `sendInitialUpdate`, and tells its panes through `get (uuid)` and FinderIndex through its tell API. Panes hold no attachment, no listener and no lookup of the finder node; no pane reaches upward (pane nodes can sit under `edge` nodes, `jam_MatrixComponent.cpp:71-77`). The `events` maps and root listeners are deleted (findings 1, 15, 16, 27, 33).
3. List commands go to the list pane by `get (uuid)` and `invoke`, not through `Id::command` (finding 17).
4. Request rows come from the Step 3 table; `getRequestRows` is deleted (finding 14). Expect keys are parsed once in the `expect` attachment (finding 18); history is loaded once in the `history` attachment (finding 20); panes are created by type (finding 21).
5. `resized` takes the search pane height from the LookAndFeel (Step 8) and writes no geometry by child position (finding 19).
6. The `numFinderSnapshots` attachment tells the list pane to redraw only the folder it shows (finding 28).
**Inventory:** API "Create a state value", "React to one value", "Owner tells a child"; Pattern rows 1–3, "Owner tells children and workers".
**Validation:** zero `model.state.addListener` and zero `events` maps in `jam_finder`; every `ParameterAttachment` in `jam_finder` is a FinderComponent member; panes read no Model value by themselves.

### Step 6: List selection is one parameter
**Scope:** `jam/jam_finder/finder/jam_DirectoryListComponent.{h,cpp}`.
**Action:**
1. The selection SSOT is the finder node's `path` parameter. A user selection writes it through the Model API; FinderComponent's `path` attachment tells the list which row to show selected and tells the preview (Step 7). `ItemComponent` drops `isSelected`; `paint` reads the list's row selection (finding 22).
2. `refreshComponentForRow` updates `existingComponentToUpdate` when it shows the same line; a selection change only repaints (finding 22, ARCHITECT: *"that parameter change should not trigger rebuild"*).
3. `selectedLines` stores paths, not index line numbers (finding 23). History append goes to the host on `status` (finding 24). Guards use the assert form (finding 25).
**Inventory:** API "ListBox row reuse"; Pattern "Owner tells children and workers".
**Validation:** moving the selection builds no `ItemComponent` and shapes no glyph.

### Step 7: Preview reacts to `path` only
**Scope:** `jam/jam_finder/finder/jam_PreviewPane.{h,cpp}`.
**Action:** the preview pane holds no attachment and no listener. FinderComponent's `path` attachment tells it the file to show (Step 5); a snapshot publish tells it nothing (finding 29). Parse jobs use `jam::ThreadPoolJobs<ParseJob>`; the generation counter, the lock and the second job pattern are deleted (findings 30, 31). The extension comes from Step 3 (finding 32).
**Inventory:** API "Job slot"; Pattern "Owner tells children and workers".
**Validation:** a snapshot publish rebuilds no preview; the pane reads no Model value by itself.

### Step 8: Pane geometry through the LookAndFeel
**Scope:** `jam/jam_style/jam_StyleCustom.{h,cpp}`; `jam/jam_gui/widgets/jam_TextEditor.cpp:2165-2186`; `eve/Source/layout/style.css` `.metrics`.
**Action:**
1. `StyleCustom::getPanePadding` reads `StyleManager::getMetrics<int> (getStyleSheet(), Id::paneComponentPadding)` (the END form) (finding 45).
2. `getSearchBarPadding` joins its family (virtual) (finding 46); new `getSearchPaneHeight()` in the same family gives the pane border + search padding + cell height; `FinderComponent` (Step 5) and `EVEView::getFinderHeight` (Step 9) read it (findings 19, 49).
3. CSS: `--PaneComponent--padding: 4` and `--PaneComponent--padding{Top,Right,Bottom,Left}: 4` in the EVE sheet (ARCHITECT: *"should just 4px max ... not reduced()"*).
4. The status-row decision has one source: the terminal mode shows the status bar, and layout tests visibility only (finding 47).
**Inventory:** API "LookAndFeel metric"; Pattern "Component asks the LookAndFeel", "Gap row".
**Validation:** no finder file calls `getMetric`/`getMetrics`; panes show a 4 px gap and 4 px inner padding on all sides.

### Step 9: EVE host
**Scope:** `eve/Source/EVEView.{h,cpp}`, `eve/Source/EVETerminalProcessor.{h,cpp}`, `eve/Source/layout/parameters.md`.
**Action:** the finder reset is one state update through the Model API, not a 17-id loop (finding 48); `getFinderHeight` reads `getSearchPaneHeight` and `getMetrics<int>` (finding 49); sinks and requests use the Step 3 table and a `HashMap<std::string_view, …>`, with no text round trip (finding 50); one write function for the command and finder-request lanes (finding 51); the `finderRoot` broadcast row goes (its role is `numFinderSnapshots`).
**Inventory:** API "Argument scan", "Key lookup", "Count row".
**Validation:** zero finder id lists in EVE; zero `juce::Identifier` made from protocol text.

### Step 10: Clients
ARCHITECT: *"no cli, no error with tmux, it's only one liner conf."* The cell CLI part of this step (finding 52, I8) is removed (2026-12-03).
**Scope:** `eve/Source/shell/eve`, `eve/Source/shell/powershell_integration.ps1`.
**Action:** Shell: restore the terminal on `EXIT INT` (finding 54); PowerShell writes an error and exits 1 on no match (finding 55).
**Inventory:** API "Argument scan", "Key lookup".
**Validation:** no text-test chain; the terminal mode is restored after ctrl+c.

### Step 11: Remaining Steps 1–12 artifacts
**Scope:** `jam_RangedDirectoryIterator_windows.cpp`, `jam_TerminalDisplay_posix.cpp`, `jam/jam_fuzzy/finder/jam_BonusMatrix.{h,cpp}`.
**Action:** name the UTF-8 factor and assert the conversion result (finding 37); one named constant for `/dev/tty` (finding 53); `ListDocument::firstColumn` replaces the copy (finding 40); named timeout (finding 41); remove unused variables (finding 42); `setScheme` parses the pattern again (finding 43).
**Validation:** each cited line changed as stated.

## Findings not carried into code steps

- Comment and doxygen drift (findings 44, 46 comments, 53 comments): post-audit Housekeeper doxygen pass.
- Rejected (no solution offered): 38, 39.
- Rejected with citation: I1 (`generation` supersedes rows that `hasNextJob` does not cover, `jam_ThreadPoolJobs.h:101-104`); I2 (one stamp per root, reported to ARCHITECT in that sprint); I3 (whatdbg trace `juce_ThreadPool.cpp:259` under an unbounded queue); I4/36 (CODING: *"inject at the call site, never store"*).
- I5–I7: covered by Steps 7, 3, 8.

## BLESSED Alignment

- **B:** FinderComponent (an `OwnerComponent` through `MatrixComponent`) owns the finder node and creates its parameters; its panes are attached children; FinderIndex is a worker that the owner tells; jobs own only their inputs.
- **L:** the slot, the snapshot, the processor and each pane have one job each; lookups replace text-test chains.
- **E:** CAST rows replace literals; asserts replace silent fails.
- **S (SSOT):** one finder node, one selection parameter, one request table, one pane geometry source.
- **S (Stateless):** panes and list rows hold no copy of Model values.
- **E (Encapsulation):** owner tells children; no getter for decisions; no model-root listener.
- **D:** the message thread never waits; published snapshots never change.

## Verification

- ARCHITECT builds: `cast cast/spell.md --debug` in `eve/`, `ling/`.
- Runtime: start EVE at `~`, ctrl+f: the list streams; selection moves without a stall; esc closes without a stall; panes show 4 px gap and padding.
- whatdbg pause during a home walk shows the message thread idle in the run loop.

## Risks / Open Questions

None.

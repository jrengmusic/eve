# PLAN: index-lane

**RFC:** none. The objective comes from ARCHITECT's prompts in this session.
**Date:** 2026-12-03
**BLESSED Compliance:** verified
**Language Constraints:** C++17 / JUCE 8.0.17 / JAM. The projects are jam (jam_core, jam_finder, jam_fuzzy, jam_gui, jam_style), ling and EVE.

## Context

ARCHITECT's runtime faults:

- *"start at home, ctrl+f, no index ever build"*.
- *"cd to eve, UI frozen"*.
- *"after ~1-2min blocking UI, now finder have index"*.
- Backspace inserts whitespace.
- *"text 12, pading 4, SearchBar height 20"*.
- *"padding is metrics, must come from css"*.

ARCHITECT's design and scope, verbatim:

- *"virgin? stream, result store on disk as cache, memoize - existing, memoized, instant load - file change? rebuild index never destructive ... when newest index rebuild, finder render new list. this is pattern with ling."*
- *"Finder index is identical to tree-sitter graph, which is ling syntactic lane"*.
- *"so the scope is jam, ling, then eve. SSOT at jam, both project consume"*.
- *"what's wrong with stamping root? ... why we need to reinvent new pattern?"*

The isomorphism, from the reads:

- **ling syntactic lane.** `ParseJob` handles one unit, one file row (`ling/Source/Processor.h:360-405`). It runs: read source → `Wyhash::hashBytes` → `readSwapFile` (stamp hit) or `parse` + `writeSwapFile` → set `isFinished` → `triggerAsyncUpdate` (`Processor.cpp:962-1036`).
  - `handleAsyncUpdate` installs a result unless `next…Jobs` holds a newer job (`Processor.cpp:1388-1395`, `:1566-1575`).
  - `setJob`/`removeJob`/`getFinishedRows` are `template <typename Job>` (`Processor.h:754-824`).
  - The swap is a `jam::Document` with its root stamped (`Index.cpp:91-125`).
- **Finder.** One unit is one folder: readdir → hash → swap hit or sorted listing → install.
- **Contract filter.** "One unit per root" keeps a second job pattern: `WalkJob` spawns pool jobs itself (`jam_FinderIndex.cpp` `WalkJob::runJob`). MANIFESTO E: *"A new pattern where one already exists is always wrong."* One unit per folder remains.

Today's faults, cited:

- The cache is written only at walk end (`setDocument`).
- `setRoot` → `stopJobs` → `removeAllJobs (true, -1)` on the message thread (`jam_FinderIndex.h:65`). This is the freeze.
- `Fuzzy::Finder` is rebuilt per publish, and its `~Impl` waits 4000 ms (`jam_BonusMatrix.cpp:57-61`).
- `textEditorModes` `deleteBackward` is `insert` only (`jam/cast/terminal.md:2258`).
- The editable `TextEditor` always reserves a status row (`jam_TextEditor.cpp:2181`).

## Language / Framework Constraints

- One object, one translation unit. Templates stay in headers (CODING.md placement table).
- Submodule files include nothing. New files are listed in `jam_core.h`/`jam_core.cpp`.
- ling includes `<JuceHeader.h>` per file (`ling/Source/Index.h:2`). That is ling's own established form.
- Ignore LSP errors. The compiler is the truth.

## Framework Inventory

### 1. API

| Need | Module | API | Source | Step |
|---|---|---|---|---|
| Job slot: replace with no wait, queue next, install on finish | ling (to lift) | `setJob`, `removeJob`, `getFinishedRows`, `waitForJob { -1 }`, `noWait { 0 }` | `ling/Source/Processor.h:733-824` | 4, 5 |
| Pool remove semantics | JUCE | `ThreadPool::removeJob (job, true, 0)` signals and returns. The job stays until it ends. | `juce_ThreadPool.cpp:250-277` | 4 |
| Swap write | jam + JUCE | `jam::Document::write (juce::OutputStream&)` (SwapWriter), `juce::TemporaryFile::overwriteTargetFileWithTemporary` | `jam_Document.h:1191`; `ling/Source/Index.cpp:99-125` | 4 |
| Swap read | jam + JUCE | `jam::Document::read (sourceText, stored)` (SwapReader), `static Document::getValid (doc, Validator)`, `juce::MemoryMappedFile` | `jam_Document.h:1606`, `:1313-1324`; `Index.cpp:69-84` | 4 |
| Document type swap reader | jam | `static jam::CssDocument::read (text, stored)`, `static jam::LanguageDocument::read (text, stored, library)` | `ling/Source/languages/CssLanguage.cpp:10`, `LibraryLanguage.cpp:27` | 6 |
| Root element on every document | jam | `Document::Document()` creates `root`; `getRoot()` | `jam_Document.cpp:226-239` | 4, 6 |
| Content hash | jam | `jam::Wyhash::hashBytes` | `jam_HashMap.h:81`; `Processor.cpp:995` | 6 |
| Version id | jam | `Id::version` | `jam/cast/core.md:224` | 4 |
| Directory listing | jam | `jam::RangedDirectoryIterator`, `jam::DirectoryEntry` | `jam_RangedDirectoryIterator.h` | 7 |
| Sorted listing document | jam | `jam::DirectoryDocument` (`getDescendants`, `findLine`, `isFolder`, `applyToChildren`) | `jam_DirectoryDocument.h`, `jam_ListDocument.h` | 6 |
| Fuzzy pipeline | jam_fuzzy | `Fuzzy::Finder` (`setItems`, `setPattern`, `readResults`) | `jam_BonusMatrix.h:385-423` | 8 |
| CSS metric | jam_style | `StyleCustom::getMetric<float>` | `jam_StyleCustom.cpp:596-609` | 2 |
| Editor default mode | jam_gui | `terminal.getProperty (Id::defaultMode)` | `jam_TextEditor.cpp:1099` | 3 |

### 2. Pattern usage

| Pattern | Exemplar | Use sites | Step |
|---|---|---|---|
| Replace a job: `removeJob (running, true, noWait)` succeeds → start the new job; else queue it in `nextJobs` | `Processor.h:754-777` | `Processor.cpp:1233` (ParseJob) | 4, 5, 7 |
| Install a finished job unless superseded, then `removeJob` (start the queued job) | `Processor.cpp:1388-1395`, `:1566-1575` | parse, units | 5, 7 |
| Destructor waits for each owned job | `Processor.cpp:30-43` | `~Processor` | 4 |
| Stamp the root, then write the swap through a temporary file | `Index.cpp:91-125` | `ParseJob::runJob` `:1010` | 4, 5, 6 |
| Read the swap, then `getValid` + compare the stamp | `Index.cpp:69-84` | `ParseJob::runJob` `:999`, `Index.cpp:183` | 4, 5, 6 |
| Hash source bytes before swap lookup | `Processor.cpp:993-999` | ParseJob | 6 |
| Host CSS metric for a search bar | `tit/Source/HistoryView.cpp:82-87` | TIT | 2 |
| Key-mode table cell | `jam/cast/terminal.md:2245-2260` | `TextEditor::getDefaultKeys` | 1 |

### 3. Names

| Family | Members | Intent | Step |
|---|---|---|---|
| ling job slot | `setJob`, `removeJob`, `getFinishedRows`, `jobs`, `nextJobs` (`Processor.h:754-824`, `:991-1006`) | Replace with no wait, queue, install | 4 |
| JUCE job | `juce::ThreadPool`, `juce::ThreadPoolJob` | Pool and job | 4 |
| ling swap statics | `readSwapFile`, `writeSwapFile`, `addStamp` (`Index.h`) | Stamped swap I/O | 4 |
| jam document swap | `Document::write`, `Document::read`, `Document::getValid`, `SwapWriter`, `SwapReader` (`jam_Document.h:949-1040`, `:1191`, `:1313`, `:1606`) | Serialized element tree | 4 |
| Document type static reader | `CssDocument::read (text, stored)` | Restore a typed document | 6 |
| ling timeouts | `waitForJob`, `noWait` (`Processor.h:733`, `:740`) | Named timeouts | 4 |
| Style padding getters | `getPaneBorderSize`, `getLinePadding` (`jam_StyleCustom.cpp:120`, `:356`) | `BorderSize<float>` from CSS | 2 |
| CSS metric ids | `paneComponentPadding*` (`jam/cast/style.md:42-45`) | `--<Component>--padding<Side>` | 2 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "No bail-out guards" | Positive nesting; result returns | `Index.cpp:69-84` |
| "Structured bindings for all pair/tuple results" | `const auto& [rowIndex, job] : jobs` | `Processor.h:818` |
| "Use the framework API fully" | `TemporaryFile`, `MemoryMappedFile`, `Document::write/read/getValid`, `Wyhash` | `Index.cpp:69-125` |
| "Uniform signature in the type" | `Function::Map<…, void (juce::ValueTree&)>` | `Processor.h` `Events` |
| "No `==` / `!=` on strings" | `compare (…) == 0` | `Processor.cpp:1421` |

### 5. Absence

| Need | Query | Result |
|---|---|---|
| A job-slot type in jam | `ling workspaceSymbol setJob`/`getFinishedRows` | Only `ling/Source/Processor.h` |
| Stamped swap I/O in jam | `saw find readSwapFile|writeSwapFile|addStamp` in jam | Only in `ling/Source/Index.*` |
| `Id::hash` in jam | `saw find "\| hash "` in `jam/cast/core.md` | Only a `Chars` row (`:1156`). There is no `@id hash`. |
| Search-bar padding metric | `saw find SearchBar` in `jam/cast/style.md`, `eve/Source/layout/style.css` | None |

## Design

1. **jam owns the lane contract.**
   - `jam::ThreadPoolJobs<JobType>` is the job slot, lifted verbatim from ling `Processor.h:733-824`.
   - `jam::Document` gets the stamped swap statics, lifted from ling `Index.cpp:69-125`.
   - ling and Finder consume both.
2. **Finder unit = one folder.** A `FolderJob` (`ParseJob`'s twin) reads one folder (readdir), hashes the listing, and then:
   - on a swap stamp hit, it takes the stored listing;
   - on a miss, it builds the sorted listing `DirectoryDocument` and writes its swap.

   It lists the child folders, sets `isFinished` and triggers.
3. **Install on the message thread, as ling does.** Each finished folder document is installed unless superseded. Each child folder gets `setJob`. The first walk streams by construction: every installed folder is visible at once.
4. **Instant load.** The index of a root is loaded from the root's stamped swap before any job runs. The rebuild jobs run in a building index. The shown index is replaced only when the building index has no running and no queued job. This is non-destructive. A rebuild with an equal root hash changes nothing.
5. **No wait on the message thread.** `setJob` uses `noWait`. Only the `ThreadPoolJobs` destructor waits.

## Validation Gate

CONDUCTOR validates each step against MANIFESTO.md, NAMES.md, ~/.carol/CODING.md, the Inventory rows of the step, and the locked PLAN. @Auditor runs once, after ARCHITECT's runtime report.

## Steps

### Step 1: Backspace in prompt mode
**Scope:** `jam/cast/terminal.md:2258`.
**Action:** Change the `deleteBackward` cell of `textEditorModes` from `` `insert` `` to `` `insert prompt` ``.
**Inventory:** Pattern "Key-mode table cell".
**Validation:** One cell changes, and the row order is unchanged.

### Step 2: Search-bar padding from CSS
**Scope:** `jam/cast/style.md` (after `:45`), `jam_style/jam_StyleCustom.{h,cpp}`, `eve/Source/layout/style.css` `.metrics` (after `:1358`), `eve/cli/Source/style.css` `.metrics` (after `:205`).
**Action:**
1. Add the `@id` rows `searchBarPaddingTop/Right/Bottom/Left`.
2. Add `juce::BorderSize<float> StyleCustom::getSearchBarPadding() const`, built from `getMetric<float>`.
3. EVE CSS: `--SearchBar--padding{Top,Right,Bottom,Left}: 4`.
4. CLI CSS: the same four keys at `0`.

**Inventory:** API "CSS metric". Names "Style padding getters", "CSS metric ids".
**Validation:** The padding comes only from CSS, and no literal appears in C++.

### Step 3: Search-bar height
**Scope:** `jam_gui/widgets/jam_TextEditor.cpp:2175-2186`, `jam_finder/finder/jam_SearchPane.cpp` `resized`, `jam_finder/finder/jam_FinderComponent.cpp:181-197`.
**Action:**
1. In the editable branch, reserve the status row when `statusBar.isVisible()`, or when `Id::defaultMode` is `map::EditorMode::terminal`. The terminal keeps its rows (`jam_TextEditor.h:1767`).
2. `SearchPane`: the bar bounds are `getSearchBarPadding().subtractedFrom (getContentBounds())`.
3. `FinderComponent`: the search height is the pane border + the padding + `cellHeight`.

**Inventory:** API "Editor default mode", "CSS metric".
**Validation:** The terminal winsize does not change. The bar height is the text height + the CSS padding.

### Step 4: jam lane contract
**Scope:**
- New `jam_core/concurrency/jam_ThreadPoolJobs.h` (a template, header only), listed in `jam_core.h` after `jam_Mailbox.h` (`:137`).
- `jam_core/document/jam_Document.{h,cpp}`
- `jam/cast/core.md`: add `@id hash`.

**Action:**
1. `template <typename JobType> class ThreadPoolJobs`.
   - Members: `jam::HashMap<int, std::unique_ptr<JobType>> jobs`, `nextJobs`, `std::shared_ptr<juce::ThreadPool> pool`, `static constexpr int waitForJob { -1 }`, `noWait { 0 }`.
   - Constructor `explicit ThreadPoolJobs (std::shared_ptr<juce::ThreadPool>)`.
   - `setJob (int row, std::unique_ptr<JobType>)`, verbatim body from `Processor.h:755-777`.
   - `removeJob (int row)`, verbatim from `:788-804`.
   - `jam::Array<int> getFinishedRows() const`, verbatim from `:814-824`.
   - `bool hasNextJob (int row) const`.
   - `JobType& getJob (int row)`.
   - The destructor runs `pool->removeJob (job, true, waitForJob)` for each job, as `Processor.cpp:34-42` does.
   - `JobType` exposes `std::atomic<bool> isFinished`.
2. `jam::Document` statics, lifted from ling `Index.cpp`. The stamp ids are `Id::hash` and `Id::version`. The version is a parameter.
   - `static void addStamp (Document&, juce::int64 hash, const juce::String& version)`.
   - `static juce::Result writeSwapFile (const juce::File&, const Document&)`: the body of `Index.cpp:103-124`, with the error text as `swapFile.getFullPathName()` + the stream error.
   - `template <typename DocumentType> static bool isStamped (const DocumentType&, juce::int64 hash)`: the compare of `Index.cpp:78`, for `Id::hash`.

**Inventory:** API "Job slot", "Pool remove semantics", "Swap write/read", "Version id". Names "ling job slot", "JUCE job", "ling swap statics", "jam document swap", "ling timeouts".
**Validation:**
- The bodies match ling line for line, with names generalized only from `rowIndex` to `row`.
- No wait outside the destructor.

### Step 5: ling consumes the jam contract
**Scope:** `ling/Source/Processor.{h,cpp}`, `ling/Source/Index.{h,cpp}`.
**Action:**
1. Delete the `setJob`/`removeJob`/`getFinishedRows` templates and the `waitForJob`/`noWait` constants from `Processor.h`.
2. Delete the `| @id  | hash ...` row from `ling/cast/identifiers.md:55`, because jam owns `Id::hash` now. ling already uses jam's `Id::version` without its own row.
3. `parseJobs`+`nextParseJobs` and `unitsJobs`+`nextUnitsJobs` become `jam::ThreadPoolJobs<ParseJob>` and `jam::ThreadPoolJobs<UnitsJob>` on the shared `pool`.
4. `indexJobs`/`nextIndexJobs` keep their prerequisite ordering (`Processor.cpp:1238-1310`). That is not the slot pattern, and the slot type does not take it.
5. `Index::addStamp` calls `jam::Document::addStamp (document, hash, ProjectInfo::versionString)`, then adds `Id::language` and `Id::family`.
6. `Index::writeSwapFile` calls `jam::Document::writeSwapFile` and prefixes `text::Diagnostics::failSwapWrite` on failure.
7. `readSwapFile` keeps `language->read` and uses `jam::Document::isStamped`.

**Inventory:** Patterns "Replace a job", "Install unless superseded", "Stamp + swap".
**Validation:**
- ling behaviour is unchanged: same jobs, same stamps, same files.
- ling builds.

### Step 6: `DirectoryDocument` swap
**Scope:** `jam_core/document/jam_DirectoryDocument.{h,cpp}`.
**Action:** Add `static std::unique_ptr<DirectoryDocument> read (std::string_view paths, std::string_view stored)`, in the family of `CssDocument::read` (`CssLanguage.cpp:10`). It builds the document from `paths`, then calls `Document::read (paths, stored)`. The stamp sits on the root (`jam_Document.cpp:228`).
**Inventory:** API "Document type swap reader", "Root element", "Content hash".
**Validation:** A written swap reads back with the same stamp.

### Step 7: Finder lane — `FolderJob` and the folder index
**Scope:** `jam_finder/finder/jam_FinderIndex.{h,cpp}`.
**Action:**
1. Delete `WalkJob`, `CacheJob`, `parts`, `partsLock`, `pendingWalks`, `generation`, `stopJobs`, `setDocument` and `getSortedLines`. Old code goes first.
2. Add `FolderJob : juce::ThreadPoolJob`, the twin of `ParseJob`.
   - Inputs: the folder path, the walk rules (from `Id::walker`/`Id::walkerSkip`), and the swap file.
   - `runJob`:
     1. List the folder with `RangedDirectoryIterator`.
     2. Hash the listing with `Wyhash::hashBytes`.
     3. `DirectoryDocument::read` the swap and check `isStamped`.
     4. On a miss, build the sorted listing, `addStamp` and `writeSwapFile`.
     5. Set `document`, the `childFolders` names and `isFinished`.
     6. `owner.triggerAsyncUpdate()`.
3. `FinderIndex` owns `jam::ThreadPoolJobs<FolderJob> folderJobs`. Folder paths are interned with a row index for each folder path.
4. `handleAsyncUpdate`, as in `Processor.cpp:1388-1395`. For each row of `getFinishedRows()`:
   1. Unless `hasNextJob (row)`, install the folder document in the building index.
   2. Call `setJob` for each listed child folder.
   3. Call `removeJob (row)`.
5. While the shown index is empty (first walk), the building index is the shown index. Installs publish `finderRoot` as each folder lands.
6. When the building index has no running and no queued job, it becomes the shown index, and the root swap is written.
7. A `cwd` change calls `setJob` for the root row of the new root. No call waits.

**Inventory:** API "Job slot", "Swap read/write", "Directory listing", "Sorted listing document", "Content hash". Patterns "Replace a job", "Install unless superseded", "Hash source bytes before swap lookup".
**Validation:**
- No message-thread path waits.
- A superseded folder result is never installed.
- The shown index changes only by install (first walk) or by a complete replace (rebuild).

### Step 8: Fuzzy search over the folder index
**Scope:** `jam_fuzzy/finder/jam_BonusMatrix.{h,cpp}`, `jam_finder/finder/jam_FinderIndex.cpp`.
**Action:** Build one `Fuzzy::Finder` with the `FinderIndex`. A shown-index change calls `setItems` with that index's documents. The superseded `Finder` jobs stop through `revision`. Remove the per-publish rebuild (`jam_FinderIndex.cpp:408`).
**Inventory:** API "Fuzzy pipeline".
**Validation:** No `Finder` is destroyed on the message thread outside `~FinderIndex`.

### Step 9: Consumers
**Scope:** `jam_finder/finder/jam_DirectoryListComponent.cpp`, `jam_ListPane.cpp`, `eve/Source/EVEView.cpp:980-984`, and every file that the compiler names after Steps 7–8.
**Action:** Read the folder listing of the shown index in place of `getDocument()`. Browse reads one folder document. Search reads the documents under the folder.
**Inventory:** API "Sorted listing document".
**Validation:** Every call site compiles. No consumer copies lines.

## BLESSED Alignment

- **B.** `ThreadPoolJobs` owns the jobs. `FinderIndex` owns the shown and building indexes.
- **L.** The job slot, the swap I/O and the unit work are three objects with one job each.
- **E.** Named timeouts. The padding comes from CSS. There are no bail-out guards.
- **S (SSOT).** One jam contract, consumed by ling and Finder.
- **S (Stateless).** Jobs hold calculation inputs and their own result only.
- **E (Encapsulation).** Each install replaces a complete folder document. A rebuild replaces a complete index.
- **D.** The message thread never waits on the filesystem.

## Risks / Open Questions

None.

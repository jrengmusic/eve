# RFC: EVE — Terminal Grand Scheme

**Project:** EVE — the terminal unit, an audio plugin hosted at END
**Location:** `~/Documents/Poems/dev/eve/` (clean slate — empty at RFC time)
**Author:** COUNSELOR, transcribing ARCHITECT's rulings — 2026-08-29
**Status:** Founding document. Every claim carries a citation; every ruling is ARCHITECT's.

> **[AMENDED 2026-10-04 — names]** ARCHITECT: *"END is host, not terminal. the
> terminal unit is EVE as plugin unit hosted at END"*; *"just like whelmed a
> markdown/mermaid renderer/editor unit hosted at END"*. At RFC time this
> project was named END and the host was named Nexus. This document now names
> the terminal unit EVE (`~/Documents/Poems/dev/eve/`) and the host END
> (`~/Documents/Poems/dev/end/`). A lowercase `nexus` path, with its line
> numbers, cites the host tree as it was at RFC time
> (`~/Documents/Poems/dev/nexus/`); that directory no longer exists. `Nexus`
> is today the host class inside END (`end/ARCHITECTURE.md:204`).

---

## 0. Mental Model — Read This First

**We are not developing existing terminal architecture.** The design in this document
is above and beyond agent training data. Every mainstream terminal emulator surveyed
below — kitty, ghostty, wezterm, alacritty, iTerm2 — fails the property EVE exists to
deliver. Training priors about "how terminals work" describe the failed designs, not
this one. An agent that reaches for the familiar terminal mental model is reproducing
the documented failure.

**This is also not greenfield.** ARCHITECT has more than a decade of expertise in
exactly this field: production real-time audio architecture (where lock-free hot
paths are mandatory, not optional) and sophisticated UI/UX engineering. Every
component of this design either already exists as working code in jam/endless/nexus
or has a cited external precedent. The composition is the novel part.

**The one-sentence design:**

> The terminal is a pure producer with audio-thread discipline; the content lives in
> an append-only logical-line SSOT (a jam::Document Model); the widget is a pure view
> that derives the wrapped layout per current width at paint. Resize re-derives
> layout from logical lines — there is nothing to destroy.

**The isomorphism, stated once:**

No wait, no yield, no sleep, no contention on the producer — exactly like an audio
thread. The clock is controllable via a virtual audio device.

> **[AMENDED 2026-10-20 — the isomorphism, current state]** The current map, read from source:
>
> | Audio plugin (JFS) | EVE today |
> |---|---|
> | `FilterStripProcessor` (plugin processor) | `EVEProcessor` |
> | `FilterStripAudioProcessor` (the chain) | `EVETerminalProcessor` — ARCHITECT: *"EVEAudioProcessor should be renamed as EVETerminalProcessor but treated exactly like JFS AudioProcessor, IDENTICAL topology, identical ownership, treading etc"* |
> | `processBlock` (the clock) | `audioDeviceIOCallbackWithContext` of `EVETerminalProcessor`, the tick of `jam::VirtualDevice` (`EVETerminalProcessor.cpp:576-585`) — *"processBlock drains the bytes"*; *"writing bytes is processBlock"* (§8, amendment 2026-10-29) |
> | `juce::dsp::ProcessSpec` at `prepare` | the terminal spec at `prepare`: *"exactly like process spec for init"* |
> | `setOversamplingFactor` → `setFactor` (run-time resize, `FilterStripAudioProcessor.cpp:103-128`, `jam_Oversampler.cpp:66-91`) | `setWinsize`: *"setFactor IS setWinsize, it's resizing buffer for processing"* |
> | `parameterChanged` → `Function::Map` setter → `calc()` (`FilterStripAudioProcessor.cpp:155-159`, `TETRIS.md:139-160`) | a VT command → `Function::Map` entry → state update: *"command is command… how the internal handles it are ISOMORPHIC"*. The entry point differs: a command arrives in the byte stream, in order, never through `parameterChanged`. |
> | Analyzer pulls through `userInterfaceGetters` on a timer (`kuassa_Analyzer.h:301-305`) | `TextEditor` pulls the history lane and the live lane through `userInterfaceGetters` on a timer |
> | `getStateInformation` / `setStateInformation` | the same — the state machine is the state blob; END is the host |
>
> Transport law: ARCHITECT, *"there is no try-lock. ALWAYS LOCK FREE"*; *"READ
> HOW JUCE DID IT. why the fuck we need to redesign atomic transport?"*. The only
> crossing primitive is `juce::AbstractFifo`: two `juce::Atomic<int>`, one atomic
> read or store per call, no loop, no yield (`juce_AbstractFifo.h:319`,
> `juce_AbstractFifo.cpp:67-140`). Data waits only for two clocks: the
> clock tick and the `TextEditor` timer.
>
> **[AMENDED 2026-10-27 — two state lanes, one tree]** The
> terminal state machine was nine APVTS parameters; REAPER listed them as host
> parameters, and the clock wrote them through `setValueNotifyingHost`, which
> takes a lock. ARCHITECT: *"using setValueNotifyingHost is smell, this mean
> we're still using automatable parameters … what i really mean with
> non-automatable parameter is PARAMETER tree still attached to APVTS but it's
> not audio parameter, still could be event driven with
> valueTreePropertyChanged. this like panel component (ui size, oversampler,
> etc) on JFS"*.
>
> | Audio plugin (JFS) | EVE today |
> |---|---|
> | APVTS, `parameters.md` (automatable host parameters) | the AudioModel lane: automatable parameters only (`zoom`, `bypass`) |
> | panel and settings state in the model tree, event driven | the Model lane: `jam::Model`, rows in the `## model` table of `parameters.md` (`parameters.md:14`), built by `jam::ModelLayout` (`EVETerminalProcessor.cpp:27-28`), its tree the `terminal` child of the APVTS state |
>
> - ARCHITECT on the lanes: *"AudioModel for true audio parameter lane, as
>   automatable parameter, while Model lane for any event driven state machine
>   that is non automatable, real time safe on its own thread, guaranteed
>   thread safe on other thread, always concurrent with atomic, think of it
>   like reverse direction of APVTS. dont treat it like written on stone"*.
> - ARCHITECT on the direction: *"IIUC EVE is the other way around,
>   everything starts at Audio thread, it's processor events that drives how
>   widget rendered."*
> - ARCHITECT on the scope: *"we only need to build jam::Model as Terminal
>   complete state machine, all terminal events including OSC 133 and future
>   shell integration is jam::Model parameter, still attached to APVTS hence
>   it's a valid stateInfo that the framework guarantee for instance
>   serialisation and state preserverance"*.
> - ARCHITECT on the tables: *"parameters.md always for automatable
>   parameter, a parameter can host can automate. this is plugin_bootstrap
>   (that synced identically with KANJUT) contract that JFS use … the most
>   elegant way is actually BOTH, [1] is the bootstrap, then [2] only call to
>   build"*.
> - Precedent: endless — `terminal::Model : jam::Model`, *"reader thread
>   writes parameters, timer flushes to ValueTree, UI reads ValueTree"*
>   (`endless/Source/terminal/Model.h:17-28`). ARCHITECT: *"you could learn how
>   endless manage its terminal state machine … factually raw bytes test beats
>   all terminal in comparison"*.
> - The producer writes with `storeValue`: an atomic store and a dirty mark,
>   no lock, no allocation, no message. EVE flushes the Model at vblank, not on
>   a timer.
> - The clock: PTY readiness and the clock run on one serial context, and each
>   tick is a zero-sample block. The transport law above holds: no lock, no
>   wait.

---

## 1. The Problem — Proven Unsolved, From Source

**Claim (ARCHITECT):** no available terminal survives window resize without
destroying content, and none decouples terminal state from rendering without locks.

**Verified from local source checkouts, file:line cited:**

| Terminal | Storage | Resize destroys? | State ↔ render coupling |
|---|---|---|---|
| **kitty** | Wrapped grid, `next_char_was_wrapped` per cell (line.h:62) | Yes — segments wider than new width skipped entirely (resize.c:224-227); widen copies `MIN(old,new)` cells, no recovery (resize.c:383) | Mutexes on write-buf + parser (screen.h:154, vt-parser.c:239); render reads cells **unsynchronized** — not SPSC, not a design |
| **ghostty** | Wrapped pages, `wrap`/`wrap_continuation` flags (page.zig:1953-1963) | Yes — discards cell managed memory on OutOfSpace (PageList.zig:1815-1828); deferred-reflow TODO admits the gap (:1273) | One mutex over the entire terminal state between IO and renderer (renderer/State.zig:13-17) |
| **wezterm** | Wrapped `VecDeque<Line>`, `wrapped()` cell attribute (screen.rs:24, line.rs:1088-1092) | Yes — alternate screen truncated/discarded outright (screen.rs:236-244); prunes lines, admits losing cursor↔line association (:149-151, :183-187) | `Mutex<Terminal>` (parking_lot) on every access (localpane.rs:126) |
| **alacritty** | Wrapped grid, `WRAPLINE` cell flag (cell.rs:28) | Yes — shrink discards truncated cells; narrow-then-widen does not restore (resize.rs:245-389, row.rs:71-87) | `Arc<FairMutex<Term>>` shared by PTY reader and renderer (sync.rs:11-49, window_context.rs:53) |
| **iTerm2** | **Scrollback = raw unwrapped logical lines**, wrap derived per width and cached (LineBuffer.h:242-250, LineBuffer.m:265-276) | Scrollback: **no**. Live + alternate grid: **cleared and reset** (VT100ScreenMutableState+Resizing.m:72-89) | Mutation thread owns state; main thread joins by **pausing the parser** (`performSynchroDanceWithBlock`, :5971-5987) — consumer blocks producer |

**Verdict:** zero of five have the full property. Four of five store the wrapped grid
as the truth — the lossy representation *is* their design. All five couple state to
rendering: four by mutex, iTerm2 by letting the renderer pause the parser. Nobody has
a processor/editor split where the widget can never block or destroy the content
model.

**The one partial insight in the field:** iTerm2's LineBuffer independently proves
the logical-line-SSOT half works at production scale — for scrollback only. Even
they stopped there: live grid destructive, threads joined.

**Each half of EVE's design is separately proven feasible** (iTerm2 the storage
half; endless/jam the lock-free transport half — see §2). **Nobody has composed
them.** The composition is EVE.

**Honest boundary:** alternate-screen content belongs to the application, which
redraws on SIGWINCH — that is the VT contract. No terminal can preserve what it does
not own. EVE's non-destruction guarantee covers everything EVE owns: primary-screen
content and the entire history.

---

## 2. Own Prior Art — Cited

### 2.1 endless (old END, OpenGL interface) — lock-free where the five others are not

Full lock audit of `~/Documents/Poems/dev/endless/Source`: exactly three locks,
**none on the state↔render path**:

1. `Processor::callbackLock` (Processor.h:327) — its own doc: *"Same implementation
   as AudioProcessor::suspendProcessing"* (Processor.cpp:359-360). The standard JUCE
   plugin lifecycle gate on entry into `process()` (reader thread at
   ProcessorEvents.cpp:422, message ingress at Session.cpp:350). Paint never takes it.
2. `Daemon::connectionsLock` (nexus/Daemon.h:413) — IPC connection registry.
3. `WindowsTTY::writeLock` (WindowsTTY.h:347) — serializes writes *to* the child PTY.

Content flows parser → render lock-free. endless proves the transport discipline —
and still produces "garbage text when resizing just like other terminals," because
its storage model is still the wrapped grid. Storage was the missing half.

### 2.2 nexus (the HOST — old END's app shell) — the thread contract already written

`~/Documents/Poems/dev/nexus/ARCHITECTURE.md:116-118` documents a three-thread
contract in ARCHITECT's own hand:

| Thread | Touches | Forbidden |
|---|---|---|
| **Reader** (TTY, high priority) | terminal::Model atomics, Buffer\<Row\> cells, CellFifo push | ValueTree, CodeModel, mutex, allocation, block |
| **Timer** (JUCE) | flush dirty atomics → ValueTree | Buffer\<Row\>, CodeModel |
| **Message** (main) | ValueTree via listener, CellFifo drain | atomics (except flush) |

Plus: "The paint path NEVER writes" (:127); ValueTree exclusive to message thread
(:133). This is the discipline EVE formalizes — already proven in a shipped app.

### 2.3 The ValueTree lesson

nexus/endless used `jam::Model` (ValueTree) as the content-adjacent Model. Failure
mode, ARCHITECT-diagnosed and structurally confirmed: string/`juce::var` allocation
per property write, listener machinery per node — allocation-per-write by
construction. Agents under pressure hack around it and regress into the terminal
mental model. ValueTree remains correct for *scalar/mode state* (the APVTS analog);
it is disqualified as the *content* store.

---

## 3. The Architecture

### 3.1 The bounded hot path — the load-bearing fact

VT semantics — cursor addressing, SGR, erase, scroll regions — are defined **only
within rows × cols**. The mutation surface is O(grid): fixed, small, bounded by max
window size, like an audio block. Everything that scrolls off the top is **retired:
complete, immutable, append-only**. Above the grid is storage, not processing.

Two rates, two owners:

- **Byte rate** (hot): reader thread mutates the bounded active grid. Transient
  working state, MANIFESTO **S** — lives and dies within the operation.
- **Scroll rate** (cold): retired lines cross the FIFO once, complete at creation —
  MANIFESTO **E**'s happiest case. The SSOT ingests them append-only.

### 3.2 Terminal ≙ text editor, simplified

A terminal is TEXT with a caret, history, scrollback — a text editor whose edit
pattern is *simpler* than an editor's: mutation confined to the bounded tail,
everything above write-once. The mental-model shift, verbatim ARCHITECT: *"terminal
only produces; cache and buffer belong to a STATE."*

### 3.3 The SSOT — logical lines in a jam::Document Model

**Ruling: the content SSOT stores width-independent logical (unwrapped) attributed
lines.** The wrapped grid at any width is a *derived layout* — a materialization,
rebuilt from logical lines on resize. Wrapping is lossy; wrap flags on a wrapped
grid (the approach of kitty/ghostty/wezterm/alacritty, and of the current CellFifo
`isContinued` marker) cannot round-trip narrow→widen. Logical lines can.
Precedent at production scale: iTerm2's LineBuffer (§1).

**Why jam::Document is the Model:**

- The Document engine is the framework's generic parser: a domain injects its
  Vocabulary (character sets) and Rules (token-consumption hooks) and produces
  typed Tokens and an Element tree (jam_Document.h:20-24). Every existing domain —
  XML, HTML, CSS, Markdown, Mermaid — processes **bytes** through exactly this shape.
- It is allocation-disciplined: contiguous UTF-8 source, cursor-walk tokenization,
  `Owner<Element>` arena with **stable Element addresses across insertion** (jam_Document.h:25-28)
  — insertion post-construction is architecturally supported. This is the profile
  ValueTree lacks.
- It is fast, proven this month: CAST parses, resolves, validates and generates
  thousands of LOC subsecond, one shot. jam::Document/Markdown was hardened by the
  CAST self-hosting sprints immediately before this RFC.
- Placement resolves all prior objections: the Document lives **message-side only,
  single-threaded, append-only, at line-retirement rate** — never shared across
  threads, never touched by the hot path. Appending a retired line is *creation*
  ("complete at creation"), not mutation.

> **[AMENDED 2026-09-15]** Ruled and proven by measurement (buffer-bench sprint,
> tests/buffer_bench/artifacts/results.md): line lookup is `Document::Index` — a
> nested counted B-tree (arity 16) over the line-element chain, index-only
> (Element* leaves, zero content copies). Cold jump and scroll beat every
> chain-only strategy by 4–5 orders of magnitude at 10⁶–10⁷ lines; append tax
> nil. Measured constants: 310–850 B/line resident (varies with measurement
> point across runs — results.md:3, results-run1.md:3, results-run2.md:3),
> 89 B/line wire-encoded, ~100 µs cold-page rehydrate, spill write
> ~1.2 M lines/s.

### 3.4 TerminalParser is already a Document-domain parser

The correspondence is structural, not nominal:

| jam::Document engine | TerminalParser (jam_terminal/parser/) |
|---|---|
| Vocabulary — character sets | VT byte classes: C0, intermediates 0x20-2F, parameters 0x30-3F, finals 0x40-7E |
| Rules — consumption hooks | DispatchTable: O(1) `(state, byte) → (nextState, action)` |
| Tokens — typed spans | Print runs, CSI/OSC/DCS/APC sequences |
| Cursor walk | Byte-at-a-time DFA with UTF-8/OSC/DCS accumulators |

Both are one construct: a DFA over a character-class vocabulary with tabled
consumption rules emitting typed tokens. The VT parser is *specified* in the
literature as exactly that table.

**Ruling: TerminalParser stands as-is** — the VT domain's byte-level parser,
parallel to how CssDocument/MarkdownDocument each own their domain tokenization
(all domains parse raw bytes: e.g. `parse (binary.data, binary.size)`,
jam_Css.cpp:85). It is not rebased onto the Document engine. Its output splits into
two token species:

- **Content tokens** (print runs → text): Document material.
- **Imperative tokens** (cursor, erase, scroll): grid commands driving the bounded
  working grid — never document structure.

> **[AMENDED 2026-10-20 — the parser is AnsiDocument]** ARCHITECT: *"our
> terminal parser now is AnsiDocument"*. `AnsiDocument` is the decode-in half
> (`jam_AnsiDocument.h:1-9`; `jam_terminal.h:68-69`), a jam::Document domain.
>
> - **Vocabulary today:** text, SGR, CUF (`cursorForward`), OSC 8, OSC 1337,
>   newline (`jam_AnsiDocument.cpp:189-199`, `:620-630`). The CSI vocabulary
>   already names cursor position, erase, scroll and the scroll region
>   (`generated/jam_Terminal.h:916-1002`); they are not in the dispatch table yet.
> - **Command dispatch:** each command is a `Function::Map` entry keyed by its
>   final byte or SGR code — the
>   isomorph of the JFS `parameters` map. Commands apply in stream order
>   (`build`, `:201-202`).
> - **State and content:** the state a command leaves (modes, cursor, margins,
>   pen) is the state machine, kept as processor state through stateInfo. The
>   cells a command clears or moves are content, never ValueTree (§8).
> - **Restartable parse:** `addLines` appends raw bytes; `Document::parse()`
>   tokenizes from `tokenStart` and stops before an incomplete UTF-8 tail; an
>   unterminated escape tail is kept for the next append (`jam_AnsiDocument.cpp`,
>   `addLines`, `build`).
> - **Allocation:** the build allocates (token array, line children, cells).
>   Thus `AnsiDocument` as a whole belongs on the message side (§3.3). The PTY era
>   splits it (§3.6 amendment).

### 3.5 ANSI is a wire encoding — at exactly two edges

Between the edges, everything lives as clean UTF-8 + structure, the same substance
Markdown or HTML hold after their parse:

```
PTY esc bytes ──▶ TerminalParser (decode) ──▶ bounded grid ──▶ retirement
                                                                  │
                          message side                            ▼
   widget ◀── per-width layout (derived) ◀── Document SSOT ◀── CellFifo
     │
     ├──▶ pixel backend: glyphs (jam glyph pipeline → Vulkan/software LLGC)
     └──▶ terminal backend: cells → GraphicsEngine (encode) ──▶ esc bytes out
```

Decode in, encode out. `ANSI ↔ UTF-8`, materialization per backend — same law as
`"M 57 d 55 Z"` → `juce::Path`.

### 3.6 The pipeline, end to end

> **[AMENDED 2026-10-20 — the pipeline on the JUCE plugin contract]** The terminal
> writer does not wrap: ARCHITECT, *"wrapping and reflow is RENDERING concern. NOT Terminal
> Video job… it should just print to materialise not the layout engine… the widget, the
> Viewport: DECOUPLED"*.
>
> **The contract.** ARCHITECT: *"NO POKING LAYERS. MUST BE ENCAPSULTED"*. JUCE
> plugin contract: *"View → Model (APVTS) → parameterChanged() → Chain;
> Visualizer pulls via getters"*, *"Visualization pulls; ProcessorChain never
> pushes"* (`TETRIS.md:79-99`). The View tells and pulls. It never writes into
> the chain.
>
> **Two rendering layers.** ARCHITECT: *"our Terminal LLGC is juce contract, can
> be used to paint any component into terminal context… we can use it as SSOT
> for our terminal round trip now. because we will WIRE PTY"*.
> `terminal::GraphicsContext` materialises cells, and `GraphicsEngine` writes
> bytes. The Vulkan LLGC (with its software fallback) renders pixels on the
> message thread. *"Paint is NOT MATERIALISATION. Paint is a call for whatever
> ALREADY MATERIALISED… materialisation can be done ANYWHERE"*.
>
> - **Rows.** ARCHITECT: **"Rows unbounded, rows count"**. A grid row is one
>   logical line of any length; `winsize.rows` bounds only the row count.
>   `GraphicsContext` clips vertically only.
> - **Cold and hot.** The AST, the materialiser, the rings and the grid are cold
>   resources, owned by the chain and sized at prepare; hot state holds
>   pointers (`TETRIS.md:230-285`).
> - **Style.** The materialiser uses the plugin_bootstrap Style: the
>   processor-owned `PluginEditorLayout` (`fonts`, `getOrCreateSettings`) and
>   the process-wide `StyleManager` (`jam_StyleManager.h:22`), the lane of cast
>   `printHelp` (`Help.cpp:10-35`).
> - **No lock.** Each FIFO has one writer and one reader.
>
> **The PTY era.** The TTY has no thread. ARCHITECT:
> *"why cant we use AUDIO thread as the READER thread?"*. The clock tick
> (`EVETerminalProcessor::process`, `EVETerminalProcessor.cpp:801-820`) writes the
> queued input (`tty->write (input)`), and decodes in `jam::TerminalProcessor::process`. The
> decoder writes the engine rows through the `AttributedString` API. The View writes
> the input lane through `chainEvents[Id::terminalInput]`. Every "reader thread" and
> "CellFifo" row of this RFC describes the superseded design.

### 3.7 Resize — the property, proven by construction

- History: logical lines, width-independent → re-wrapped at paint for any width,
  losslessly, round-trip narrow↔widen exact.
- Live primary screen: bounded grid rewrapped from logical knowledge at retirement
  boundaries; the app-owned alternate screen redraws itself per the VT contract.
- SIGWINCH path: TTY `TIOCSWINSZ` → processor resizes bounded grid → widget
  re-derives layout. The widget never owned content, so it can destroy none.

> **[AMENDED 2026-10-20 — resize is setWinsize, the setFactor isomorph]**
>
> - **Init.** `prepare (spec)` sizes the cold resources once, from
>   `prepareToPlay` inside `suspendProcessing` (`FilterStripProcessor.cpp:103-116`).
> - **Run time.** ARCHITECT: *"winsize could be change RUNTIME exactly like
>   setFactor, setFactor IS setWinsize, it's resizing buffer for processing"*.
>   EVEView writes the `winsize` row. A change of the row calls
>   `terminalProcessor.prepare()` (`EVEProcessor.cpp:229-230`), and
>   `EVETerminalProcessor::prepare` sets the winsize
>   (`EVETerminalProcessor.cpp:759-762`).
> - **History.** Never touched, never sent again (*"not even SIGWINCH
>   should touch it"*). Rows that leave the live count retire to the history as
>   appends.
> - **Widget.** The `TextEditor` reflows its documents for its width through
>   `ReflowDocument::setRows` (`jam_ReflowDocument.cpp:763`, `:776`).
> - **Two scrolls.** ARCHITECT: *"our widget scroll is actual scroll, a Viewport
>   scroll, never conflate them"*. Terminal scroll is SU / SD inside the DECSTBM
>   region (`generated/jam_Terminal.h:975-976`, `:993`): a content operation.
>   Widget scroll is the `juce::Viewport` of `TextEditor`: rendering only.
> - **Why EVE differs.** Four of five surveyed terminals store the wrapped grid
>   as the truth, and all five couple state to rendering (§1). EVE decouples the
>   live buffer and the history from the layout entirely.

---

### 3.9 Storage tier and state [ADDED 2026-10-20]

ARCHITECT: *"mmap now? swap later for session restoration? most of terminal
state machine i think can be stored exactly as stateInfo blob, just like juce
dump EVE.settings for standalone, hence as a plugin it is the transport
getState/setState info with END as host"*.

- **State machine → state blob.** `getStateInformation` writes
  `model.copyState()` (`EVEProcessor.cpp:189-195`); the Standalone saves it
  when the window closes (`savePluginState`, `jam_AudioStandaloneApp.cpp:68-72`);
  a host saves it in its session.
  Scalar and mode state only (§8).
- **mmap** fits the original file: read-only, fixed size. It cannot back a
  growing history: *"If the file is resized after being opened, the behaviour is
  undefined"* (`juce_MemoryMappedFile.h:57-58`), and it has no flush — a
  `readWrite` change reaches disk *"at the whim of the OS"* (`:51-52`,
  `:101-109`).
- **Swap (the vim model)** fits the running buffer, later, for session
  restoration: block tree over the line text, changed blocks written
  (`memline.c:5-24`, `memfile.c:1-22`). The only framework path that guarantees
  bytes on disk is `FileOutputStream::flush()` → `fsync` / `FlushFileBuffers`
  (`juce_FileOutputStream.cpp:82-86`, `juce_SharedCode_posix.h:541-545`,
  `juce_Files_windows.cpp:468-473`).
- **Today.** `Document::Index` holds the B-tree and the row geometry only
  (`jam_Document.h:482-574`); the residency tier of §3.3 is not in the code
  (no spill, rehydrate or eviction in `jam_core/document`).

> **[AMENDED 2026-10-25 — the record outlives the view]** ARCHITECT: *"GUI is
> ephemeral … all state machine, swap, history etc could always outlives GUI.
> gui only materialisation, on demand"*; *"TextEditor INDEED hold the history
> but already materialised on demand. that's exactly the design. but the
> document SSOT outlives the widget."*; *"follow JUCE pattern, API verbatim?
> within the adherence into our CONTRACT?"*.
> - `EVETerminalProcessor` owns the history record, `jam::TerminalSwap`
>   (`EVETerminalProcessor.cpp:377`, `:812`).
> - Writer side, after JUCE `AudioFormatWriter::ThreadedWriter`: the history
>   FIFO carries the rows, `pull()` drains it on the message thread, and
>   the record appends each block to its file. The bytes are the
>   encoding, so nothing is re-encoded.
> - Reader side, after JUCE `BufferingAudioReader`: a block holds at least
>   `bytesPerBlock` bytes and ends at a line end. `getOrCreateBlock` parses one
>   block from the file. `setNextReadPosition` keeps at most `numBlocks` blocks
>   and the open block.
> - Receiver, after JUCE `AudioThumbnail`: the TextEditor lays out the blocks
>   that the view needs and keeps the line count and pixel height of every
>   block. A width change lays out every block again (SPEC Feature 2.1).
> - The history is read-only (R7). The TextEditor edit machinery and insert
>   mode are deleted.
>
> **[AMENDED 2026-10-25 — full throttle, O(visible)]** ARCHITECT: *"the events
> chain should not be manually managed, lock free, wait free, yield free,
> always full throttle"*; *"audio never drop anything, not even a single
> sample"*; *"can we make it always O(1)?"*:
> - Each clock tick decodes until the PTY is empty
>   (`EVETerminalProcessor.cpp:810-819`). The decoder never
>   waits for the view. It publishes the newest frame when the live lane is
>   empty, and the engine grid holds the live screen.
> - The clocks size the history FIFO at `prepare`: one block's output bound
>   times the blocks per vblank. `HISTORY_CAPACITY` is deleted. Input whose
>   output does not fit stays in the PTY (*"PTY holds the input"*).
> - The view pulls on `juce::VBlankAttachment` (`jam_TextEditor.cpp:168`).
> - The view scrolls by lines from the tail (`scrollOffset`, `scrollRow`, with
>   the existing `jam::Scrollbar`), eased by rows. It lays out only the visible
>   lines, so a resize, a font change and the editor teardown cost the
>   visible lines, not the history.
> - Bundled fonts come before the OS in the fallback search. EVE bundles the
>   Nerd Font symbol face.
>
> **[AMENDED 2026-10-27 — the state machine is the Model tree in stateInfo]**
> The *"State machine → state blob"* item above is now exact: the terminal
> state machine is a `jam::Model` whose tree is the `terminal` child of the
> APVTS state. `getStateInformation` flushes the Model, then saves it with
> `model.copyState()`.
> - On `setStateInformation`, EVE suspends processing. The terminal Model takes
>   the restored values (`jam::Model::replaceState`), and its tree replaces the
>   restored child in the incoming state. Then the APVTS replaces its whole tree
>   (`juce_AudioProcessorValueTreeState.cpp:396-400`), so one tree remains.
>   `jam::PluginEditor` owns `onSetState`, so the restore uses no callback.
> - The record is `jam::TerminalSwap` (index and segment files, a two-slot
>   live file), not `SwapDocument`.
> - A row's atom count is its content end. ARCHITECT: *"no second copy of
>   truth allowed."*
> - Init, resize and history capacity prepare through `prepareToPlay`.
>   ARCHITECT: *"make it consistent then"*.

### 3.10 One raster code, two lanes [ADDED 2026-10-20]

ARCHITECT: *"juce rasterizer is SLOW. we have FAST LANE with Vulkan, with its
software fallback, why cant we use that as the SSOT?"*; *"Vulkan can stays with
its message thread contract, while Terminal could be used in any context"*.

- **Fast lane = raster SSOT [AMENDED 2026-10-20].** ARCHITECT: *"do not
  change Vulkan CONTRACT. it must stays as is. we only abstract its software
  rasterizer being used as SSOT on TerminalGraphics"*. The terminal lane draws
  its rasters through the software rasterizer of the fast lane,
  `LowLevelGraphicsGlyphRenderer` over the software renderer
  (`jam_VulkanEngine.h:38-42`). The Vulkan GPU path and its message-thread
  contract (`jam_VulkanImagePixelData.h:40`) stay as they are, and they serve the
  View only.
- **GlyphRasterizer.** The rasterising core leaves `GlyphAtlas`: backend
  configuration and key → coverage into a caller-owned buffer, through the
  already-shared `MonoCoverageWriter` (`jam_GlyphAtlas.h:144`,
  `jam_GlyphAtlas.cpp:617-625`, `jam_TerminalGraphicsContext.cpp:365-366`).
  Each lane keeps its own cache: the Vulkan atlas under its message-thread
  contract (its `cache` changes with no lock, `jam_GlyphAtlas.cpp:143-153`), the
  terminal engine as cold resources.
- **Allocation.** The paint is creation, so it can allocate (MANIFESTO E);
  `juce::EdgeTable` allocates per construction (`juce_EdgeTable.cpp:301-303`)
  and runs only in the paint. The audio thread rasterises nothing.
- **Raster configuration [AMENDED 2026-10-21].** ARCHITECT: *"rasterizer/embolden
  should be at LLGC only"*; *"the sole author should be Style since the SSOT is
  css-settings. so css carried by binary as default, write to disk as settings
  (exactly like other settings contract), settings always win, when a project did
  not "open" the parameter as settings, Style always return the default carried
  css"*; *"LookAndFeel communicate to GlyphAtlas. Window is responsible for
  rendering engine, PluginEditor should not ever know about Vulkan"*.
  1. `GlyphRasterizer` holds the backend, gamma, contrast, embolden and the
     coverage table. `GlyphAtlas::setRasterization` / `setEmbolden` tell it and
     flush the cache (`jam_GlyphAtlas.cpp:65-75`).
  2. `StyleManager::getFontsStyleValue` returns the settings sheet value
     (`Id::toTag` key) when the project opens it, else the CSS `@font-face`
     attribute (`jam_style/style_manager/jam_StyleManager.cpp:115-126`). JFS carries the
     CSS default only (`jreng-filter-strip/Source/layout/style.css:216-224`).
  3. `StyleTheme` (the LookAndFeel) tells the atlas
     (`jam_StyleTheme.cpp:25-45`). `StyleManager` registers embedded faces in
     `jam::Typeface` and holds no atlas call (`jam_StyleManager.cpp:99-101`).
  4. The `VulkanEngine` constructor default stays (*"do not change Vulkan
     CONTRACT"*).

### 3.11 EVE-Finder-Parity [ADDED 2026-10-30; RENAMED AND EXTENDED 2026-10-30]

The earlier title was "File browser and Preview". ARCHITECT: *"the best context to
DESIGN, is probably EVE-Finder-Parity."* ARCHITECT ruled the rename of this section.

> **[AMENDED 2026-12-01 — hygiene]** ARCHITECT: *"update the whole grand-scheme, and multi
> part plan. hygiene, delete supersed/completed. my rules here supersed all. finder design
> exactly like we discuss now."* The side panels, the `ls` file list, the LIST mode, the
> Finder widget of tracker rulings 30 to 49, the GIF frame note and the order of work are
> deleted from this section. The `ls` navigation is done: OPEN mode
> (`EVEView::registerOpenMode`, `EVEView.cpp:598-615`). The markdown panel is done
> (`EVEView::addMarkdown`, `EVEView.cpp:790-834`). The GIF frame position is done: the
> decode places each frame at its left and top, with its disposal
> (`jam_ImagePreviewComponent.cpp:93-108`). The canon of the Finder work is
> `PLAN-finder-0-tracker.md`, rulings 1 to 29b and 50 to 80.

**FuzzyFinder [ADDED 2026-12-01].** The canon is tracker rulings 50 to 80. The plan
`PLAN-fuzzy-finder.md` is done and deleted.
- *"ctrl+f to open modal component at active prompt"*.
- *"FileTree and SearchBar already exists on jam now, used by tit History. but we're using
  it now at gui as widget. siblings to TextEditor at EVEView"*. Superseded by ruling 67:
  *"we also have our own PopupMenu wrapper, since take over chrome with glass, already
  cross platform. used by Selector IIRC"*. The host is a `jam::PopupMenu` that holds
  `FinderComponent`.
- *"2 mode, typing search bar like fzf, and browsing file tree like Finder"*.
- *"search bar IS fzf. eve finder IS fzf. only different on representation."*
- The design constraint: *"be very careful with the design. must be SSOT, UNIVERSAL,
  GENERAL, not hardcoded to specific pattern."*

ARCHITECT's vision, verbatim. Each line is a ruling.

- **Goal.** *"running "ls" command turn EVE into FULL FEATURE parity with
  Finder/Explorer"*:
  - *"list of files could be clicked, navigate with keyboard shortcut (jump
    flash, this actually already implemented on endless)"*;

**Preview — one component.**
- *"Preview need component, not inlined. Because we also want gif to be animated,
  that's need timer."*
- *"the component could be SSOT, exactly ONE path, on API, only differs what
  dictate the layout, and what command tell them to be visible."*
- The layout of the one component:
  1. Overlay on a third-party CLI's cell box. Owner: ARCHITECT *"Siblings via
     owner"* — the painter is a child of the TextEditor content (`component.md:10`,
     primary `0`).
- *"render on eve native Preview widget that have IDENTICAL UX to Finder/Explorer
  right side "Preview/Gallery column""*.
- The native Preview takes a file path (the `preview` Model row). The EVE `image`
  operation stays: *"keep for now, but NOT for native Preview (Component)."*

**Third-party takeover (SKiT).**
- *"we dont reinvent new protocol, we only take over terminal bytes and render them
  on actual GUI widget, at message thread, with currently exist widely adopted
  terminal image protocol, our default is iTerm2."*
- *"if any application use Sixel, Kitty, iTerm2 image protocol EVE will take over"*.
  *"shell integration for SkiT protocol meaning we must also ready for CLI that uses
  kitty image protocol"*.
- *"we capture the fzf state, listen (fully event driven) to whatever terminal
  command it communicate with tty, get the layout, and politely "hijack" the
  rendering. we render into our own "Preview" overlay component layout exactly on
  that box"*; *"it's layout in cell, perfectly scaled always fit into whatever fzf
  set the layout, maintaing its aspec ratio"*.
- The field, read 2026-10-30. fzf draws no image. It passes the Kitty APC
  `\x1b_G`, Sixel DCS `\x1bP…q` and iTerm2 `\x1b]1337;` bytes of its preview
  command through (fzf `src/terminal.go:87-99`, `:5132`). Its script runs
  `kitten icat --unicode-placeholder`, `chafa` or `imgcat`
  (`bin/fzf-preview.sh:61-81`). It exports the box as `FZF_PREVIEW_COLUMNS`,
  `FZF_PREVIEW_LINES`, `FZF_PREVIEW_TOP` and `FZF_PREVIEW_LEFT` (man page
  `:887-894`). ARCHITECT: *"the round trip could be REALLY slow … sometimes the gif
  run, sometimes it just stall and could choke the terminal"*.

**Threads and encapsulation.**
- *"when we render on actual Component (message thread), we now have FULL CONTROL,
  we never choke terminal as lock free hot path. Message thread free to spawn
  parallel job, pipe to Vulkan immediately one shot to memoized (ephemerally, when
  the "widget") exists, but still respecting the encapsulation. meaning
  juce::Component contract still exactly native juce API calls, never poke, never
  acknowledge Vulkan or any rendering enginer downstream."*
- The tick carries metadata only (pixel size, cell box). The bytes go through the
  `images` lane into the record. The decode to pixels is the Preview's.

**TextEditor.**
- *"TextEditor inline image are for Rich Text rendering such as Markdown or inline
  mermaid. different contract, does not overlap."*
- For terminal images, the TextEditor *"only "reserve the space", to reflow, wrap,
  unwrap, etc."* The grid placement `{cell box, image number}` is the reserved space.
  The TextEditor raises its rows to the box.

**Styling [ADDED 2026-10-30].**
- ARCHITECT: *"the styling, the separator etc is juce native contract with LAF, our
  Style. we could use END separator with its SVG Flex, SSOT"*.
- END's separator, read 2026-10-30:
  - The component is `jam::PaneEdge` (`jam_gui/layout/jam_PaneEdge.h`). Its
    `paint` (`:59`) calls `StyleCustom::drawPaneEdge`. It never lays itself out
    (`:78-82`).
  - END's `ENDLookAndFeel::drawPaneEdge` paints the `resizerBar` segments through
    `jam::Svg::Flex::paint` (`end/Source/lookAndFeel/ENDLookAndFeel.cpp:435`).
  - `Svg::Flex::paint` fits each 9-slice segment with `RectanglePlacement::stretchToFit`
    (`jam_graphics/svg/jam_SvgFlex.cpp:95-113`).
  - The asset is `end/Source/config/svg/resizerBar.svg` (ids `left`, `centre`,
    `right`). `ENDLookAndFeel::loadGraphics` fills the segments from the `flex` config
    child (`end/Source/end/EventRegistration.cpp:135-151`).
  - The step from the file `resizerBar.svg` to the `flex` property `resizerBar` is not
    yet read.
> **[AMENDED 2026-11-05 — preview, open and the contract, ARCHITECT verbatim]**
>
> **Preview.**
> - *"rendering as our own Preview sidepanel actually trivial, already done couple of times
>   in the past ... but we have never successfully implement the correct ISOMORPHIC
>   ABSTRACTION to layout back to terminal cell."*
> - *"TextEditor only reserve the layout, still the integration must be seamless, must be
>   REALLY FAST, could be done in parallel"*.
> - *"we literally could materialise anywhere, anytime, and overlay back to whatever
>   protocol, to whatever "layout", our own Preview side panel, terminal protocol rendering,
>   etc it does not matter."*
> - *"as UI/UX user always saw it being rendered on terminal, but as a system it's always
>   decoupled, we always process/read/write/materialise/render image on message thread,
>   LITERALLY."*
> - *"although our TerminalGraphics actually have capabilities to render bytes back as
>   pixel. those seam still must be working, but not as our Preview path. I want to enforce
>   the architecture fully widget wise on juce::Component native contract. no poking layers.
>   TerminalGraphics lane are final alternatives only when it was proven to be only way"*.
> - *"PreviewComponent is SSOT for SKiT protocol"*; *"native eve image protocol is iTerm2"*.
>   ARCHITECT replaces the second quote: *"those rulings from understanding that we need the
>   bytes. still we have always bidirectional read/write decode/encode to widely adopted
>   terminal image protocol, that's SKiT is all about. not reinventing new pattern but extend
>   it, able to receive if any CLI asks for specific protocol such as Sizel, Kitty or iTerm2.
>   but at the point where we could handle better, a more BLESSED approach, we always
>   implement the best, the fastest, most efficient and most effective approach. since we have
>   control end-to-end. the whole stack, encapsulated."*; *"why not just the file as metadata?
>   suffice? isnt that better and fit the contract? why would we need the bytes?"*.
> - fzf: *"there's a pattern, an isomorphic abstraction. for fzf to tell chafa as its preview.
>   we dont use chafa, exactly why EVE have skit with its preview component"*.
> - *"for any CLI that send bytes of images of any protocol their chosen, we politely
>   "hijack", get the file image only (materialise pixels), create juce::Image render on
>   PreviewComponent layout EXACTLY in cell as the CLI would expect. this includes animated
>   gif"*.
>
> **Open.**
> - *"the open file must be a registered command, so clicking, jump open, or pressing enter
>   on highlighted at LIST mode will call the exact SSOT method of `open file`"*. LIST mode is superseded by OPEN mode (`SPEC.md:612-614`).
> - *"everything is EVENT DRIVEN, by juce::ValueTree, state changes trigger a registered
>   command"*.
> - *"registrable callback isnt not new pattern, we use no `handlers` we have
>   commandManager"*.
> - *"even endless could freely add any open with by extension to its config"*.
> - Busy shell: *"Use the system default app"*. Rows: *"Free rows: change jam"*.
> - *"fixing VISUAL mode triggered by mouse selection / drag. current state is too
>   sensitive. small click can immediately trigger to enter VISUAL from TERMINAL, we probably
>   need to set threshold, for example dragging in range of 2 or more cell then start VISUAL
>   and select"*.
>
> **Contract for this work.**
> - *"no new semantics, no magic strings allowed anywhere, no handroll state management, no
>   manual arithmetic, no new pattern, use framework API to its fullest extent, follow
>   established pattern verbatim"*.
> - *"framework API(s) are rich jam first then juce. you probably only need to use it OOTB.
>   if there's genuienely no abstract as SSOT you can use, extend the existing."*
> - *"we only use juce::String as Input or final Output materialisation to communicate with
>   juce's API. otherwise we always use std::string/string_view everywhere. since juce::String
>   is always allocate, and could becomes slow"*.

## 4. Ecosystem — EVE and END

### 4.1 Roles

- **END** (`~/Documents/Poems/dev/end/`) — the HOST. Named Nexus
  (`~/Documents/Poems/dev/nexus/`) at RFC time: the old END application
  role. Owns: window, tabs/panes mux, sessions composition, modals, config, fonts,
  daemon. Has its own overhaul track — jam-structure adherence, lua → markdown
  tables + CSS, CAST manifest conformance. **Out of EVE's scope.**
- **EVE** (`~/Documents/Poems/dev/eve/`, this project) — the TERMINAL unit, an
  audio plugin hosted at END. Feature-modular sibling: Whelmed (markdown/mermaid) follows the same
  model, built from the exact same jam modules.

### 4.2 Mux boundary — ruled, cited

**EVE is a single-surface terminal plugin: one PTY, one buffer, one widget per
instance. END composes instances.** Cited from nexus source: the state tree
FLEX → TAB → PANE/EDGE rows where each EDGE's head/tail names a SPACE (a PANE or
another EDGE) — the working binary-split structure (nexus/ARCHITECTURE.md:263-276);
`ID::focusedPane` focus routing (:74); per-pane APVTS bridge "one per pane, paired
under the PANE" (:85-86). One plugin instance = one voice; the host is the mixer.

### 4.3 Hosting contract

> **[AMENDED 2026-11-01 — ENAX, the END host–client contract, ARCHITECT verbatim]**
> The rulings of the 2026-11-01 session replace earlier rulings where they conflict. ARCHITECT: *"our
> agreement, understanding in this session supersed all precedents rulings when
> conflicting"*.
>
> **Identity.** ARCHITECT: *"END is audio plugin host. through and through audio plugins
> host end-to-end. its default plugin is EVE with ENAX (developed with all audio plugin
> format, one by one), later will be formalised with CLAP"*.
> - *"ENAX by default will be using CLAP binary format (future work per grand scheme),
>   but our development still need to be tested with ALL AUDIO PLUGIN FORMAT FIRST."*
> - *"ALL formats means ONE at a time, for EVE. any valid audio format SHOULD WORK. any
>   3rd audio plugin with "ALL FORMAT" must be able to be loaded in END."*
> - END hosts VST2, VST3 and AU (`end/project-info.md:371-375`) and CLAP
>   (`end/Source/plugins/Nexus.cpp`, `Nexus::Nexus`). The EVE format under test is the one row
>   `files::evePlugin` (`end/cast/files.md:31`).
>
> **The name.** ENAX: *"END Native API eXtension"*. *"Native means native to END"*. ENAX
> is a contract. It is not a binary format. The plugin binary stays a true audio plugin
> in every format. ARCHITECT: *"the plugin(s) itself STILL not hardcoded to END … the
> contract formalised and enforced at RUNTIME."*
>
> **Host identity.** ARCHITECT: *"jam::PluginHostType (derived from juce::PluginHostType).
> juce's is hardcoded to known types, we NEED END as one of the KNOWN type, this is the
> SSOT seam in order we could design an SSOT "registrable" rules for END-EVE (and future
> END's "in-house" plugin)."*
> - A jam patch registers END in JUCE's own shape, after the `SADiE` precedent
>   (`juce_PluginHostType.h:96`, `:190`).
> - `jam::PluginHostType` is detection only. It replaces the free functions of
>   `jam_core/utilities/jam_PluginHost.h`.
>
> **Client side.** `jam::ENAXClientExtensions` (*"ENAXClientExtensions"*) is the isomorph
> of JUCE's per-format client extensions: `AAXClientExtensions`, `VST2ClientExtensions`,
> `VST3ClientExtensions` (`juce_AudioProcessor.h:1254-1284`).
> - The processor mixes it in, and jam reaches it by `dynamic_cast` (*"Mixin +
>   dynamic_cast"*). This is JUCE's default form (`juce_AudioProcessor.h:1259-1262`).
> - It holds the rule registry. ARCHITECT: *"these rules should not be scattered, BUT
>   governs by ONE RULE … so later if we need to enforce new rule, we only need to
>   register"*. One `isEND()` probe selects the END callback of each rule. Every other host
>   gets the plugin's own callback: *"as standalone, plugins that loaded into whatever known
>   hosts other than END, EVE SPEC CONTRACT must stands as is"*.
>
> **Channel.** One `extern "C"` END export, `enax_get_extension (id)`, over
> `Nexus::extensions` (`end/Source/plugins/Nexus.h:231`). It has CLAP `get_extension`
> semantics: an absent id returns nullptr. The ids are `enax.context-factory`,
> `enax.display-bounds`, `enax.key-pressed`, `enax.mouse-event` and `enax.peer-deleted`
> (*"enax.* / enax export"*; `jam/cast/core.md:74-78`).
>
> **Rules registered today.**
> 1. Engine. The plugin always owns its `CpuGraphicsEngine`
>    (`jam_PluginEditorLayout.h:195`). Under END, END's engine paints the plugin's peers
>    through `externalContextFactory`. Elsewhere the plugin creates its own
>    `VulkanGraphicsEngine`.
> 2. Key and mouse hook. Under END, the plugin's peer gives each key and each mouse
>    event to END first (`externalKeyPressedCallback`, `externalMouseEventCallback`;
>    `jam/patch/juce-key-pressed-hook.patch`, `jam/patch/juce-mouse-event-hook.patch`).
>    *"END as host always win"*. The `engine` rule installs these hooks with the other
>    peer hooks (`jam_ENAXClientExtensions.cpp:9-31`). The `keys` rule removes the
>    `normal` and `prefix` rows of the text editor and the `open` row from the
>    defaults (`jam_ENAXClientExtensions.cpp:42-50`); the binder applies it
>    (`PluginEditor::addCommands`).
> 3. Size. Under END, the `width` and `height` ranges run from
>    `jam::PaneComponent::minimumPaneExtent` to END's display bounds.
> 4. Key binding (the command-id contract below).
>
> **Focus.** ARCHITECT: *"Focus is END responsibility"*. *"focus grabbing, asking to peer
> to front and wants keyboard etc IS NOT EVE responsibility when hosted at END"*.
> *"so END pane focus management actually only need to forward, focused PANE give the
> keyboard focus to its loaded plugin"*. *"when hosted at END the FOCUS parameter always
> being told by END always sync with Pane focus. so more handroll method, but pure event
> driven, SSOT API. still Plugin doesnt grab its own focus, only being told"*.
> - EVE's `focus` host parameter (bool, `master`; `Source/layout/parameters.md`). END's
>   pane sets it from its row's `Id::focus` (`EditorView::valueTreePropertyChanged`);
>   jam `PluginEditor` grabs keyboard focus only when it turns on
>   (`PluginEditor::addCallbacks`).
>
> **Layers and sequences.** ARCHITECT: *"prefix is only tell to "enter a layer", while
> "gg" is on "default layer""*; *"`] is entering NORMAL mode ONLY from TERMINAL mode. the
> contract is identical. one is handle by EVE itself in standalone, plugin its own
> CommandManager. while with ENAX, isEND() == true, this is END CommandManager
> responsibility to handle, and TELL eve"*.
> - One key method in `jam::CommandManager::invokeKey` for sequences and layers; a row's
>   `layer` names its layer. Under END, the hosted text editor holds no layer rows.
>
> **Transparency.** The JUCE wrappers ask JUCE's own host type: the plugin's editor wrapper
> is opaque only when the host is not END.
>
> **Command ids.** ARCHITECT: *"this is Id for command, a definitive SSOT for CALLBACKS,
> open seam for user driven config also for future API exposes"*; *"the real questions who
> own, and responsible to its own command? that's where the commandId belong."*; *"ALWAYS
> one entry point, always SSOT"*.
> - A command id is a callback id. It belongs to the owner of the state that its callback
>   changes. jam widget commands are in jam (`map::TextEditorCommandId`,
>   `map::PluginEditorCommandId`). Project commands are in the project (END and EVE
>   `map::CommandId`). This is the `ColourId` pattern (`jam/cast/style.md:66`).
> - The widget declares its default bindings by command id. *"could be overriden by config,
>   when the orchestrator TELL to register from config, disk always win. widget doesnt care
>   nor acknowledge about config on disk."*
> - One key entry per caller: `CommandManager::invokeKey` (END `ENDView.cpp:57-60`). A
>   shell command runs on the instance that read it, through its text editor's command
>   chain (`EVEView::invokeCommand`, `eve/Source/EVEView.cpp:836-845`). One binder per binary: the top orchestrator.
> - END's `keys.md` names commands only. *"parameter, commandId, etc are internal
>   implementation, probably could be exposed for API later, but never to config"*.
>
> **State that END drives goes through host parameters.** ARCHITECT: *"so ENAX host-client
> orchestration actually can be wired through APVTS, NOT by our handroll methods"*; *"zoom
> and mode are both attachable host automatable parameter"*.
> - Editor mode is widget state, not terminal state: *"terminal state is VT spec state
>   machine, cursor, command, etc Editor is widget, not "terminal""*. This supersedes the
>   2026-10-24 line *"not on a `MODE` parameter"* (§5.3 Gap 2, the nvim-parity amendment)
>   for editor mode.
> - Each widget attaches its state with `jam::Model::ValueAttachment`
>   (`jam_Model.h:293-353`).
> - END finds a hosted parameter by its name (*"By parameter name"*). The hosted
>   parameter id is format-specific: the VST2 index (`juce_VSTPluginFormatImpl.h:979-981`),
>   the VST3 `ParamID` (`juce_VST3PluginFormatImpl.h:2106-2108`) and the AU parameter id
>   (`juce_AudioUnitPluginFormatImpl.h:758-760`).
> - END works in normalised values only, through JUCE's own parameter API
>   (`juce_AudioProcessorParameter.h:105-159`). ARCHITECT: *"normalisation should not be
>   handrolled. all API already exists OOTB"*; *"parameters range could be any arbitrary
>   number while you still can get the normalised value"*.
>
> **Zoom.** Zoom is the JUCE view transform over the `zoom` parameter. It reflows: the view
> bounds are divided by the zoom before the transform (`jam_ViewEditor.cpp:96`).
> Glyphs rasterise at the scaled size
> (`jam_GlyphRasterizer.cpp:55-61`, `:463-465`). END's zoom command tells its panes to set
> the parameter: *"how about EXCLUSIVE_ZOOM? default false, means all. true means focused
> only"*.
>
> **Future work, recorded here.** CLAP as ENAX's default format: an EVE CLAP target, and
> the END CLAP host contract (`jam_clap/clap/host.h`, `hostRequestProcess`) driving the
> plugin's own `jam::VirtualDevice`, with no host clock (§8, `[AMENDED 2026-10-29]`). The
> daemon follows tmux's process model (`~/Documents/Poems/dev/tmux/`).
>
> **Plans.** `end/PLAN-enax-plugin-host-type.md` (host identity, channel, engine, key hook,
> transparency, focus, AU registration) and `end/PLAN-enax-command-id.md` (command ids,
> binding, mode and zoom parameters, copy and paste).

> **[AMENDED 2026-11-20 — server mode (daemon) and state transport: IMPLEMENTED, UNTESTED]**
> END Sprint 105 (`end/carol/SPRINT-LOG.md`, `end/PLAN-one-lane-native-state.md`) builds the
> daemon and the state transport of this section. Nobody has run them yet.
>
> **The daemon.** ARCHITECT: *"ONE SHAPE, ONE PATH, ONE LANE, ONE SERIALISATION, ONE SSOT. the
> difference only the IPC server lifecycle either live and die with the app, or running on
> bg"*; *"cmd+q close immediately, the app, the whole app. for Daemon mode, it destroy the GUI,
> keeping process running bg. running new instance always check whether Daemon running on bg,
> attach, create new GUI from server (this is still isomorphic to tmux)"*. The source of truth
> is `end/SPEC.md` §1.8.
> - The `server` row of `end/Source/config/display.md` turns the daemon on. Its default is
>   false.
> - A launch tests the lock `END.server` (`juce::InterProcessLock`). When the lock is free, it
>   starts the same executable detached with `--server` (`jam::ChildProcess::startDetached`)
>   and quits. When the lock is held, it connects its own tree to the daemon and quits. The
>   daemon then builds a new window from its tree (`ENDApplication::launch`, `host`,
>   `valueTreeChildAdded`).
> - A quit in server mode destroys the window and keeps `Nexus`, the audio graph and the
>   shells (`ENDApplication::systemRequestedQuit`).
>
> **State transport.** ARCHITECT: *"enax extension or IPC, CHOOSE ONE FOR ALL"* (IPC for all
> terminal state); *"why we cant simply call setStateInfo() and getStateInfo() as is?"*.
> - Live state: one IPC lane (`jam::ModelServer` in END, `jam::ModelConnection` in the
>   plugin). It is one `juce::ValueTreeSynchroniser` over the plugin's model tree, and END
>   attaches that tree under the pane row. END is the sole author of the size and the
>   new-pane `cwd`.
> - Session persistence: at shutdown, END writes each plugin's `getStateInformation` blob
>   into the `sessions` key of `END.settings`. At launch, it restores the sessions and gives
>   each blob back through `setStateInformation` before the graph adds the plugin.
>
> State transport is IPC. ENAX keeps the peer
> hooks and the server port only. The lane identity read is VST2-only (`end/CLAUDE.md`, ENAX
> Plugin Format).

---

## 5. jam Inventory — Kill / Keep / Gap

### 5.1 Kill-list (wipe clean — clean-slate ruling)

| Remnant | Why |
|---|---|
| `jam::MarkdownProjection` | Blocks store **resolved** colours (jam_MarkdownProjection.cpp:45-185) — appearance materialised into the Model. The projection concept survives; this implementation dies. |

Confirmed absent (nothing to wipe): no CodeView/CodeEditor/Code-model classes exist
in jam; no editable text buffer exists anywhere — the buffer is pure greenfield.

### 5.2 Keep-list (complete, thread-verified building blocks)

- **Atoms:** `AttributedChar` (packed 8-byte: codepoint 21b / contentTag / widthClass
  / styleId 16b / hyperlinkId 16b), `Stamp` (style interning), `Grapheme` (cluster
  interning), `Hyperlink` (OSC 8), `AttributedString` (immutable runs, `toJuce()`).
  Shared across terminal / Vulkan / markdown.
- **Processor side:** `TerminalTTY` posix/windows, `TerminalSkit` + Sixel/Kitty/iTerm2
  decoders + GIF.
- **Input encoders:** `TerminalKeyboard` (VT/xterm/progressive), `TerminalMouse`
  (X11/UTF-8/SGR).
- **Pixel backend:** `jam::vulkan::LowLevelGraphicsContext` — full juce LLGC parity
  (dedicated Glyph/Path/Image/Transparency TUs).
- **Document engine:** `jam::Document` + domain parsers, CAST-hardened.

Caveat, ARCHITECT-ruled: these parts were **never assembled into a fully working
terminal**. Subsystem completeness ≠ architecture proven. The assembly is EVE.

> **[AMENDED 2026-10-20 — inventory, current state]**
>
> - **Gone:** `TerminalParser`, `TerminalVideo`, `TerminalCellFifo`,
>   `TerminalModel`, `terminal::TextLayout` (§5.1 executed; `jam_terminal.h`
>   includes none of them).
> - **Parser:** `AnsiDocument` (§3.4 amendment).
> - **Chain parts:** `jam::ByteFIFO` (a `juce::OutputStream`, `jam_ByteFIFO.h:20`),
>   the input lane from the view to the TTY (`EVETerminalProcessor.h:374`);
>   `TerminalProcessor`, the decoder.
> - **Writer:** `jam::TerminalGraphicsContext`, the juce LLGC that materialises
>   cells (`jam_TerminalGraphicsContext.h:71`).
> - **Project chain:** `EVETerminalProcessor` (ruling: renamed from
>   `EVEAudioProcessor`, the JFS chain isomorph).
> - **Shared raster core:** `GlyphRasterizer` (§3.10).
> - **Widget:** `jam::TextEditor` (`juce::Viewport`) pulls through
>   `bindToProcessor` and a timer; it reflows over stored advances with
>   `ReflowDocument::setRows`.
> - **TTY:** `TerminalTTY` posix and windows — the PTY-era producer of the
>   input lane.

### 5.3 Gap-list (to build — the actual new work)

1. **THE BUFFER** — the Document-domain content SSOT (§3.3): append-only logical
   attributed lines, message-side, populated from CellFifo drains, serving per-width
   layout derivation. The centerpiece.

   > **[AMENDED 2026-09-15]** Design closed by measurement: Document stays the
   > SSOT (no rewrite, ARCHITECT-ruled); `Document::Index` supplies lookup and
   > owns the residency tier (1/16-RAM hot window, watermark eviction,
   > wire-byte spill, rehydrate).
2. **The widget** — plain `juce::Component` editor as pure view over the buffer;
   read-only static mode; zero backend knowledge. `jam::TextEditor` is that widget
   (`jam_TextEditor.h:121`).

   > **[AMENDED 2026-11-03 — config]** ARCHITECT: *"cancel the css, but WRITE
   > CORRECT md structure. BUT make eve config to organized like end. not just lazily
   > write all css var with double dash into table."*; *"css still the only SSOT. but
   > the contract exactly like END. binary carry default, disk always win."*;
   > *"colours should be defined with NAMES, with LIGHT/DARK theme."*; *"END and EVE
   > keys all using user friendly case. lower case with whitespace."*; *"there's only
   > ONE `mono`"*.
   > - Defaults: `ViewLayout.md` plus the binary css, written by
   >   `PluginEditorLayout::getDefaultSettings` as `## colours` (palette names, JFS
   >   else jam's nearest name, `0xAARRGGBB`), one `light | dark` table per css
   >   component, `## terminal` (ANSI 0–15 by `map::AnsiColour`; 16–255 stay in the
   >   binary css), `## metrics`, `## fonts`. No `--` key. An alpha colour is a direct
   >   `0xAARRGGBB` cell.
   > - Load: `ConfigDocument::getOrCreateDefaultFile` (front-matter version gate),
   >   `ConfigDocument::addTables` (validation and a column check against the
   >   default), `Model::setValuesFrom` over the binary default, then
   >   `setStyleValues` into the css tree — the same jam path as END's `ConfigModel`.
   >   A failure travels as `Id::message` to `EVEView::messageOverlay`; nothing
   >   asserts on `eve.md`. The `settings` lane formats its keys to tags
   >   (`ui scale` → `UI_SCALE`) in `SettingsDocument<ConfigDocument>::parse`.

   > **[AMENDED 2026-09-20]** Open items, not yet ruled: cursor shape as an arbitrary
   > codepoint, and the terminal-usage defaults (always insert mode, hidden status bar).

   > **[AMENDED 2026-10-24 — texteditor-nvim-parity sprint]** ARCHITECT:
   > *"IDENTICAL UX PARITY with neovim, but not ALL THE COMPLETE FEATURES. only
   > core editing and navigation"*. The vim core is in `jam::TextEditor`.
   >
   > **Status bar.** `jam::TextEditorStatusBar` is a child of the editor. It
   > binds the same node, has its own colour ids, and shows outside insert mode.
   >
   > **Keys.** The bindings come from the `## keys` table of `display.md`
   > (`default-eve.md:34-59`). Dispatch is through the tables `getMotions()`
   > and `getActions()`.
   >
   > **Edits.**
   > - An edit is a creation: the new line is parsed from LLGC wire bytes into
   >   the Document (*"Document always parse"*).
   > - The undo actions `InsertLine` and `RemoveLine` link and unlink line
   >   elements, and a replace is one transaction of both.
   > - Every property of the editor state machine is on the node. The editor
   >   holds no member copy of mode, cursor, anchor, count or pending operator.
   >
   > **Namespace.** The `jam::terminal` namespace is deleted. ARCHITECT: *"NO
   > FUCKING terminal namespace. DELETE. write functions at its correct
   > domain"*.
   > - The class is `TerminalGraphicsContext` (`jam_TerminalGraphicsContext.h:71`).
   > - `jam::Format` holds `appendDecimal` and `appendUtf8`.
   > **[AMENDED 2026-10-30]** Kitty returns as a read lane. ARCHITECT: *"restore
   > kitty back from past commit, we still need to provide the lane to support
   > natively third party CLI."* Third-party images are taken over and shown by the
   > Preview component; the terminal never renders them (§3.11).

3. **Vulkan cell-grid adapter** — AttributedChar grid → glyph atlas rendering path
   in jam_vulkan (does not exist; endless renders in-app today).
4. **Markdown as projection into the buffer** — Whelmed's producer: Document parse →
   attributed logical lines with style *roles* (never resolved colours), same buffer,
   same widget.
5. **[ADDED 2026-10-30] SKiT lanes** — DCS (Sixel) and APC (Kitty) envelopes beside
   OSC 1337 (iTerm2); each decoder metadata-only on the tick. Foundation: Steps
   12b-12d.
6. **[ADDED 2026-12-01] FuzzyFinder** — §3.11. `FinderComponent` in a `jam::PopupMenu`
   (ruling 67), with a `SearchPane`, a `ListPane` and a `PreviewPane` (`jam_finder`), opened
   by ctrl+f at the active prompt. The plan `PLAN-fuzzy-finder.md` is done and deleted.

---

## 6. Validation Strategy

Two jaws of the vise; both converge on the backend-swap proof:

1. **CAST --help** — the smallest live consumer: one-shot, headless, no host, no
   CLAP, no Vulkan. Validates: terminal LLGC output side + buffer + read-only widget
   + markdown projection. Currently broken; the oracle is free (HELP.md rendered
   right, style.css colours landing).
2. **EVE standalone** — the terminal itself. Validates: full processor side against
   endless's known-good behavior, the buffer under real PTY load, **the resize
   property** (the headline test: narrow→widen round-trip, byte-exact history),
   SKiT, Vulkan cell adapter.
3. **Whelmed standalone** — same buffer/widget on the pixel backend with editing and
   markdown/CSS config; proves renderer-agnosticism (one component, two backends)
   and pilots the lua→markdown config pattern for END.
4. **CLAP / END hosting** — last, after the foundation is proven; unblocks on the
   jam clap hardening track.

5. **[AMENDED 2026-12-01] Finder/Explorer parity** — fzf with `bin/fzf-preview.sh`
   (`imgcat`, `kitten icat`, `chafa`): the selected PNG and GIF fill the preview box
   with their aspect ratio, the GIF loops, the terminal never stalls. `ls`: entries
   click and jump. ctrl+f opens the FuzzyFinder at the active prompt (§3.11).

Acceptance test for the core property, stated now: fill a session with known
content; resize narrow, then back; the SSOT and the re-derived layout are
byte-identical to the original. No surveyed terminal passes this today (§1).

---

## 7. Open Design Surfaces (deliberate, not blockers)

1. **Attribute representation in the Document SSOT** — retired lines arrive as
   AttributedChar runs (text + styleId spans); the Element-level representation of
   style spans is a design decision to make deliberately at SPEC/PLAN time, not
   hack. Style *roles*, never resolved colours (the MarkdownComponent lesson).
2. **Streaming Document unification** — teaching the Document engine resumable
   parse so TerminalParser becomes a literal Document domain. Real but separable
   engine work; the retirement-boundary wiring (§3.4) needs neither seam crossed.
   Deferred unless ARCHITECT pulls it forward.
3. **Path/image degradation policy on the ANSI backend** — per-stub policy table,
   to be fixed in SPEC.
4. **Scrollback bound / spill-to-storage** — "above the grid is storage"; the
   storage tier (memory cap, disk spill, daemon persistence) is an END-transport
   era decision.

   > **[AMENDED 2026-09-15]** Deferral withdrawn by ARCHITECT. Tier designed and
   > measured: cold lines spill as ANSI wire bytes (byte-fixpoint proven,
   > 89 B/line); hot-window budget defaults to 1/16 machine RAM
   > (config-overridable via `terminal / scrollbackBudgetMb`); eviction by
   > watermark (high = budget, low = 7/8 budget); rehydrate ~100 µs per 50-line
   > page. Daemon persistence remains END-era.
5. **[ADDED 2026-10-30] Preview over TextEditor inline images** — ARCHITECT: *"Or
   Preview as an Overlay could possibly, entirely replace TextEditor inline
   image."* Open: whether the Preview also takes the Markdown and mermaid inline
   images.
6. **[ADDED 2026-10-30] whelmed as a plugin** — ARCHITECT: *"whelmed as plugin
   potentially deleted."* Open.

---

## 8. Non-Negotiables (agent contract for every future session)

- Reader thread: no ValueTree, no Document, no mutex, no allocation, no block, no
  yield, no sleep. (nexus/ARCHITECTURE.md:116 — already law once; now again.)
- The widget owns no content. The paint path never writes.
- The SSOT stores logical lines, width-independent. A wrapped grid is never the
  truth.
- ValueTree/jam::Model is for scalar/mode state only — never content.
- ANSI appears at two edges only. Between them, UTF-8 + structure.
- Style roles in state; colour resolution at materialization. Never bake appearance
  into the Model.
- No terminal mental model from training data. When in doubt, re-read §0 and §1.
- BLESSED governs; CAROL contract applies; scope is ARCHITECT's alone.

> **[AMENDED 2026-10-20 — added non-negotiables, ARCHITECT verbatim]**
>
> - *"ALWAYS LOCK FREE"* — no lock, no try-lock; every crossing is a
>   `juce::AbstractFifo` with one writer and one reader.
> - *"writing bytes is processBlock"* — the byte write is a chain verb on the
>   audio thread, never in a paint scope or a destructor.
> - *"NO POKING LAYERS. MUST BE ENCAPSULTED"* — the View tells and pulls only;
>   the chain owns its engine, rings and grid.
> - *"wrapping and reflow is RENDERING concern"* — no wrap in the writer; the
>   widget reflows.
> - *"Paint is NOT MATERIALISATION"* — paint calls only what is already
>   materialised.
> - *"CONTRACT NON-NEGOTIABLE… 0 copy 0 mutations 0 temp containers 0 shadow
>   state 0 handroll method 0 hack… MUST USE FRAMEWORK API to its fullest
>   extent… always UNIDIRECTIONAL"*.

> **[AMENDED 2026-10-27 — non-negotiables, ARCHITECT verbatim]**
>
> - *"no second copy of truth allowed."*
> - *"parameters.md always for automatable parameter, a parameter can host can
>   automate."* Terminal state is never a host parameter.
> - *"using setValueNotifyingHost is smell"* — the clock writes the Model lane
>   with lock-free stores only.
> - *"jam::Model … Model lane for any event driven state machine that is non
>   automatable, real time safe on its own thread, guaranteed thread safe on
>   other thread, always concurrent with atomic, think of it like reverse
>   direction of APVTS."* Each parameter has one writer thread.
> - *"all terminal events including OSC 133 and future shell integration is
>   jam::Model parameter, still attached to APVTS"* — a new terminal state is a
>   new `parameters.md` `## model` row, never a new channel.
> - *"make it consistent then"* — one prepare path, `prepareToPlay`.
> - *"my rulings must be documented comprehensively, so no more violation how
>   to design, extend, and scale the ARCHITECTURE and topology"*.

> **[AMENDED 2026-10-29 — the clock is the chain's own, ARCHITECT verbatim]**
>
> - *"EVETerminalProcessor should own the VirtualDevice, hence prepareToPlay
>   upstream still juce contract, we only take over the control at seam we need
>   to drive ourselves"*. `EVETerminalProcessor` owns `jam::VirtualDevice` and is
>   its `juce::AudioIODeviceCallback`; the host's `processBlock` carries audio
>   only.
> - *"dont conflate VirtualDevice == actual analog drivers. it's not.
>   VirtualDevice exists as our clock, since the architecture must use a
>   device."*
> - *"it SHOULD NOT MATTER. what binary we're using as host-client. VirtualDevice
>   as full throttle clock is EVE SPEC contract"*. One wiring in every host.
> - *"writing bytes is processBlock"* and *"the clock that drains the bytes"*
>   above now name the clock's tick, `audioDeviceIOCallbackWithContext` of
>   `EVETerminalProcessor`.
> - *"why vblank must be branched? vblank at all build contract are exactly the
>   same"* — the vblank getter posts the history writer to the processor's
>   serial context in every host.

---

## 9. Source Citations Index

- kitty: `~/Documents/Poems/dev/kitty/` — line.h:62; resize.c:83, 224-227, 383;
  screen.h:154; vt-parser.c:239, 1568-1638; screen.c:4067, 4093
- ghostty: `~/Documents/Poems/dev/ghostty/` — page.zig:1953-1963;
  PageList.zig:1273, 1638-1836, 1815-1828; renderer/State.zig:13-105
- wezterm: `~/Documents/Poems/dev/wezterm/` — screen.rs:24, 100-244;
  line.rs:1088-1092; localpane.rs:126; mux/lib.rs:104
- alacritty: `~/Documents/Poems/dev/alacritty/` — cell.rs:28; resize.rs:101-389;
  row.rs:71-87; sync.rs:11-49; event_loop.rs:51, 117-268; window_context.rs:53
- iTerm2: `~/Documents/Poems/dev/iterm2/` — LineBuffer.h:242-250, 325-326;
  LineBuffer.m:265-276; LineBlock.h:22-23, 105-131;
  VT100ScreenMutableState+Resizing.m:37-89, 141-165, 515-580;
  VT100ScreenMutableState.m:5943-6051
- endless: `~/Documents/Poems/dev/endless/Source/` — Processor.h:327,
  Processor.cpp:355-368; ProcessorEvents.cpp:415-426; Session.cpp:344-357;
  nexus/Daemon.h:413; tty/WindowsTTY.h:347
- nexus: `~/Documents/Poems/dev/nexus/` — ARCHITECTURE.md:19, 74, 85-86, 116-147,
  235-276; PLAN-END-plugin-host.md; RFC-config-migration.md
- jam: `~/Documents/Poems/dev/jam/` — jam_Document.h:20-34, 679-694;
  jam_TerminalGraphicsContext.h:332-370 (stubs), :351-353 (Amendment 16/19);
  jam_TerminalGraphicsEngine.h:164-172; jam_TerminalCellFifo.h:105+;
  jam_TerminalParser.h:112-287; jam_TerminalModel.h:129-242; jam_TextEditor.h:31-34;
  jam_MarkdownComponent.cpp:5-7; jam_MarkdownProjection.cpp:45-185;
  jam_StyleManager.cpp:8-14, 153-199; jam_Css.cpp:73-90;
  jam_AttributedChar.h; jam_Stamp.h:68-132; jam_TerminalSkit.h:95+
- JUCE: `~/Documents/Poems/JUCE/modules/juce_graphics/contexts/juce_LowLevelGraphicsContext.h:64-193`;
  `juce_gui_basics/lookandfeel/juce_LookAndFeel.cpp:86-96`

---

**ARCHITECT is supreme on decisions and judgment. Facts, cited, are the only
override.**

**JRENG!**

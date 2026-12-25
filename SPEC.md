# EVE Specification v0.0.1

**Companion:** PLAN-Grand-Scheme.md (architecture, evidence, non-negotiables — normative for all architectural questions; this SPEC does not repeat it)

## Overview

**Purpose:** A terminal application whose content is never destroyed — not by
SIGWINCH, not by window resize — and whose surface composes with Finder-grade file
navigation, built as a JAM application on the MVP audio-plugin architecture.

**Target End-User:** ARCHITECT (daily driver), then general release.

**Core Workflow:** Launch EVE → shell session in the center terminal Component →
navigate the filesystem with column lists, OPEN and the FuzzyFinder
(vim keys) → preview files → open with configured tools → resize/rearrange freely,
content always intact, full history always reachable.

**Mental model (binding):** EVE is a JAM application, NOT a terminal. Every widget
is a `jam::Component`; all state belongs to `jam::Model`-family state (scalar/mode)
and the Document SSOT (content). The terminal is one Component — the center core —
among ours.

## Technology Stack

- **Language:** C++17
- **Framework:** JAM. The module list is `project-info.md`, table `## modules`
- **Renderer:** `jam::VulkanLowLevelGraphicsContext` (GPU) and `jam::CpuLowLevelGraphicsContext` (CPU lane)
- **Build:** self-contained single-file CMakeLists (CAST target oracle), CMake + Ninja
- **Platform:** macOS (Intel + ARM) and Windows; identical DX
- **Shape:** standalone application and audio plugin (VST2, VST3, AU). END hosts it in every pane under ENAX; the CLAP format comes later (`PLAN-Grand-Scheme.md` §4.3)
- **Config:** markdown tables + CSS (CAST conventions) — no lua

## Core Principles

1. **MVP** — Model holds state; Processor (the clock's tick, audio discipline) owns
   terminal emulation; View Components are dumb, paint-only, own nothing.
2. **Host-plugin threads** — the clock's tick reads and writes the PTY and
   decodes the bytes into the engine rows; the message thread lays out and
   paints. Lock-free FIFOs (`jam::FIFO`) join them. The terminal chain starts no
   thread. The Finder index and the document loader run their jobs on their own
   `jam::ThreadPool`. The clock and the history writer run on the serial event contexts
   of `jam::SerialContext`: a serial GCD queue on macOS, a pool of one thread
   on Windows (`jam_SerialContext.cpp`, constructor). ARCHITECT: *"why cant we use AUDIO thread as the
   READER thread?"*; *"Input: READER, Audio Thread, TTY. Output: Terminal LLGC. also
   Audio thread … Renderer is Vulkan … message thread"*.
   - **The TTY backend clocks the device in the PTY's rhythm.** Each readiness
     event is one tick; its payload is the tick's numSamples: on macOS the bytes
     the PTY holds, on Windows the bytes that `PeekNamedPipe` reports queued in
     the pipe. The processor tick (`EVETerminalProcessor::process()`) never
     waits, locks, or allocates. `jam::AsyncOutputStream` in `jam_terminal` is
     the OS driver seam and paces the inter-tick period of `jam::TerminalClock`
     with each OS's native mechanism: `jam::WaitableEvent` on macOS (for XNU's
     1024-byte `TTYCLSIZE`, matching 863.5 bytes per read on `seq`,
     `jam/carol/SPRINT-LOG.md:550`), and a one-shot thread-pool timer
     (`SetThreadpoolTimer`) on Windows (for Cygwin's 128 KiB pipe) with a
     zero-byte overlapped read as re-arm. Both halves re-arm directly when the
     period is `0`, then end the listening window with `clock.listen()`. The
     period follows the measured traffic rate and never exceeds one vblank.
     ARCHITECT: *"One shared JAM type"*; *"move AsyncOutputStream to
     Terminal"*; *"the full throttle only when it RUNS … audio thread STILL LOCK
     FREE, processBlock never blocked as PROCESSOR"*; *"so no time ever lost"*;
     *"One vblank"*; *"the rhythm synchronization IS THE ABSTRACTION to
     implement"*; *"buffer size should be STILL dictated by hardware == how fast
     native tty can deliver"*; *"why no TerminalClock? i just wanted to ensure
     nothing is hardcoded, nothing is manual state management, fully event
     driven"*.
   - **The clock is the chain's own.** `EVETerminalProcessor` owns its clock,
     `jam::VirtualDevice`, and is the clock's `jam::AudioIODeviceCallback`.
     The tick (`audioDeviceIOCallbackWithContext`) runs the chain. Above the
     seam, the contract of `jam::AudioProcessor` holds: the host tells `EVEProcessor::prepareToPlay`
     and `releaseResources`, and `processBlock` carries audio only. The wiring
     is the same in every host. ARCHITECT: *"EVETerminalProcessor should own
     the VirtualDevice, hence prepareToPlay upstream still juce contract, we
     only take over the control at seam we need to drive ourselves"*; *"VirtualDevice
     exists as our clock, since the architecture must use a device"*; *"it
     SHOULD NOT MATTER. what binary we're using as host-client. VirtualDevice
     as full throttle clock is EVE SPEC contract"*.
3. **Non-destruction contract** — widget content is never destroyed by SIGWINCH or
   resize. ED 2 blanks the live screen and keeps history. Only ED 3, which the
   shell's `clear` program sends, erases history (below). EVE has no `clear`
   command. `ctrl+l` goes to the program. `[AMENDED 2026-11-10]` ARCHITECT:
   *"ctrl+l should not erase active prompt"*; *"we should adhere to shell SPEC"*;
   *"Remove the clear command"*.
4. **Terminal conformance at processor level** — VT100 spec correctness as the
   foundation, plus the xterm/modern extensions jam_terminal already encodes
   (SGR truecolor, bracketed paste, progressive keyboard, mouse SGR, and the reports in "Terminal reports"),
   and the image envelopes EVE takes over: OSC 1337 (iTerm2 `File=` and EVE's own
   envelope), DCS (Sixel) and APC (Kitty graphics).
5. **Finder truth is the filesystem** — column lists and the FuzzyFinder read the
   FS directly, keyed off OSC 7-reported cwd. The filesystem decides what is a file.
   Terminal output text is only the candidate for that test. No rule names a
   program. ARCHITECT: *"when ls "active", OSC 133 D after last called ls, mark
   "openable" file with underscore, hyperlink"*; *"must be SSOT, UNIVERSAL, GENERAL,
   not hardcoded to specific pattern"*; *"no hardcode about ls nor eza"*.
6. **Style roles in state; colours at materialization** (`PLAN-Grand-Scheme.md` §8).
7. **Two state lanes, one tree.** ARCHITECT: *"AudioModel for true audio
   parameter lane, as automatable parameter, while Model lane for any event
   driven state machine that is non automatable, real time safe on its own
   thread, guaranteed thread safe on other thread, always concurrent with
   atomic, think of it like reverse direction of APVTS."*
   - The **AudioModel lane** (`jam::AudioModel`) holds only parameters that a host can
     automate. Their rows are in `Source/layout/parameters.md`. ARCHITECT:
     *"parameters.md always for automatable parameter, a parameter can host can
     automate. this is plugin_bootstrap (that synced identically with KANJUT)
     contract that JFS use."*
   - The **Model lane** (`jam::Model`) holds the terminal state machine: the
     DEC modes, the cursor, the OSC 133 marks and every later shell
     integration state. Its rows are the `## model` table of
     `Source/layout/parameters.md`, and
     `jam::ModelLayout` builds it. ARCHITECT: *"we only need to build
     jam::Model as Terminal complete state machine, all terminal events
     including OSC 133 and future shell integration is jam::Model parameter,
     still attached to APVTS hence it's a valid stateInfo that the framework
     guarantee for instance serialisation and state preserverance"*.
   - The Model tree is one child of the `jam::AudioModel` state, so the host serialises
     it with the plugin state. It is not a host parameter. ARCHITECT:
     *"what i really mean with non-automatable parameter is PARAMETER tree
     still attached to APVTS but it's not audio parameter, still could be
     event driven with valueTreePropertyChanged."*
   - Direction: the clock produces, the view follows. ARCHITECT: *"EVE is
     the other way around, everything starts at Audio thread, it's processor
     events that drives how widget rendered."*
8. **No second copy of a truth.** ARCHITECT: *"no second copy of truth
   allowed."* A row's atom count is its content end; no counter stands beside
   it. The decoder's working state is calculation state; the Model value is
   the one permitted handoff copy between threads (MANIFESTO E, permitted
   copy 2).
9. **One prepare path.** The chain prepares in one place: the clock's start
   (`audioDeviceAboutToStart`). Only the host pair starts and stops the clock:
   `prepareToPlay` starts it, `releaseResources` stops it. Resize, history
   capacity and state restore run the same path (stop → change → start). The
   clock starts only for a valid window size and an open TTY. ARCHITECT:
   *"make it consistent then"*; *"prepareToPlay
   upstream still juce contract"*; the restart rule approved with `/go`
   (2026-10-29, Amendment A of the terminal clock plan; the plan is deleted, END `carol/SPRINT-LOG.md:186`).
   **[AMENDED 2026-11-18]** `prepare()` opens the TTY first, with the clock
   stopped, when the window size is valid. It then opens the device with the
   capacity of that TTY, and starts the clock. The chain prepares at the
   clock's start, as before. The TTY opens before the device, because the
   device follows the TTY. ARCHITECT: *"device follow tty, should not poke
   layers."*; `/go` on this order.
10. **One serial clock context.** PTY readiness and the clock run on one
    serial context. A readiness tick is a block of the bytes the readiness
    event reports; a requested tick is a zero-sample block. The spec has three
    values, set per OS where the OS differs: the device's buffer size is the
    PTY's capacity (macOS 1024, the kernel output queue; Windows one overlapped
    read); the processor's block size is the TTY read chunk, which also sizes
    the ring (ARCHITECT: *"spec.maximumBlockSize == tty.readChunkSize"*); the
    sample rate is the measured traffic rate, and its spec value sizes the
    ring only. ARCHITECT: *"why not using AudioProcessor spec as the SSOT? the
    number could be setup differently according to OS"*; *"spec has buffer
    size, block size, sample rate"*.
    **[AMENDED 2026-11-18]** The device's buffer size is the capacity of the
    PTY that the shell writes to. Each TTY backend states it
    (`TerminalTTY::getDefaultBufferSize`), and the device opens with the value
    of the TTY that is open, a fallback shell included. Before a valid window
    size there is no TTY and no open device. The next window size change
    prepares again with the TTY that then opens. `TerminalTTY::open` takes no
    buffer size: each
    backend sizes its own seams. EVE computes no capacity:
    - macOS (`TerminalUnixTTY`): 1024, the kernel output queue.
    - Windows native, ConDrv (`TerminalWindowsTTY`, pwsh and cmd): 64 KiB.
    - Windows cygwin lane (`TerminalCygwinTTY`, a shell with an msys2 or
      Cygwin runtime in its folder): the msys2 pty pipe, 128 KiB
      (`fhandler.h:2404`).
    The cygwin helper gets the same value on its command line and sizes its
    rings with it. ARCHITECT: *"understand the contract, windows native os
    64kb, always make it aligned. cygwin is 128kb? always following the exact
    system constraints"*; *"device follow tty, should not poke layers."* ARCHITECT: *"the idea is we follow what the system
    constraints so no other seam ever wait. mac value because that was mac
    system constraints"*; *"we dont set any hardcoded `value`. the value is
    what seam beyond our control capped, then we make our clock dynamically
    follow its `rhythm`."*; *"1024 for mac for example, not arbitrary magic
    value, it's mac os system tty, that we use for our event driven clock to
    SYNC. the isomorphic abstraction i believe HOLDS here. bytes are bytes no?
    we just need to integrate"*; scope of the 128 KiB: *"Cygwin lane only"*.
    **[AMENDED 2026-11-18]** The cygwin helper reads the pty master only
    through the runtime, so the runtime keeps the echo, the held input and
    the end of the stream. The helper waits on the runtime's `poll`, then
    reads the master until it is empty, and writes the drain to EVE in one
    write. The runtime's read unit (256 bytes, `tty.h:14`) and the delay of
    its select thread (`select.cc:820-822`) are the seam beyond EVE's
    control. ARCHITECT: *"FULL THROTTLE genuinely lossless full drain always,
    lock free at hot thread, any thread at tty beyond ours becomes seamless
    integration, we never choke them, we also never let them starve. no
    yield, no wait"*; *"we dont fight window, we dont fight msys2-cygwin, we
    dont fight juce, we empower our architecture with JAM to its fullest
    extent. probably the bulding blocks already exists too."*; *"READ,
    RESEARCH if you need to. dont leave any gaps for inference, no room for
    assumptions. then synthsize BLESSED approach to eliminate bottleck, hop,
    roundtrip, lost time, etc"*; `/go` on this plan.
    **[AMENDED 2026-11-18]** This block supersedes the sentence "The cygwin
    helper reads the pty master only through the runtime, so the runtime
    keeps the echo, the held input and the end of the stream." Each drain
    pass makes one runtime read first. The runtime keeps the echo, the held
    input and the end of the stream (`pty.cc:625`, `:636`, `:642-646`). The
    pass then reads the rest of the pty pipe in one read. The handle comes
    from the runtime's `_get_osfhandle` (`cygwin.din:144`,
    `syscalls.cc:3256-3258`). The read is `jam::ByteFIFO::read`
    (`jam_ByteFIFO_windows.cpp:47-69`). The seam beyond EVE's control is
    the shell program's own write. It writes 256 bytes per piece, and each
    piece has a pipe query, a write and the output mutex (`pty.cc:3418`,
    `:3448-3450`, `:1236`). Discard mode: under `FLUSHO`, the runtime read of
    each pass discards until the pipe is empty (`pty.cc:652-656`,
    `:707-708`). When `VDISCARD` (`termios.cc:507`) arrives between the
    runtime read and the bulk read of one pass, that bulk read gives its
    bytes to EVE. Echo backlog: the runtime gives at most 256 bytes of echo
    per call, echo first (`pty.cc:635-637`, `:686-693`). The pass reads the
    pty pipe after each runtime read (`cygwinPTY/Source/Session.cpp:221-225`).
    With more than 256 bytes of echo waiting, echo and pty output interleave
    per 256 bytes of echo. ARCHITECT: *"we dont fight window, we dont fight
    msys2-cygwin, we dont fight juce, we empower our architecture with JAM to
    its fullest extent. probably the bulding blocks already exists too."*;
    *"profile, pinpoint where the time goes, which seam still waits, why our
    clock still not synced to the rhythm, then synthesize the solution"*;
    *"measure. facts only. never leave any gaps for inference and
    assumptions"*; `/go` on this plan.
11. **One envelope, one path.** ARCHITECT: *"this is our open seam to transport,
    communicate, open API via shell scripting hence, any CLI … can use the exact
    consistent ONE path protocol"*. The envelope is
    `ESC ] 1337 ; EVE ; <operation> ; <key=value;…> [ : <payload> ] BEL|ST`,
    beside iTerm2's `ESC ] 1337 ; File=<args> : <base64> BEL`. ARCHITECT:
    *"change the marker "END" to "EVE""*.
    - Operations: `command` (`name=` the name of any command registered in EVE's
      command manager: EVE's, the plugin editor's or the text editor's. The
      command runs on the instance that read it, through its text editor's
      command chain, `EVEView::invokeCommand`), `preview`
      (`path=` an absolute path, with `width=` and `height=` in cells; an empty path
      shows nothing), `finder` (the keys of the `FinderRequest` table in
      `jam/cast/finder.md`). The `eve` command emits them. Shell integration puts it on
      `PATH`, so any child process can run it.
    - The `finder` reply. EVE writes one reply to the pty for each `finder`
      request: `ESC ] 1337 ; EVE; finder ; status=<n> ; key=<base64 key> :
      <base64 selection> BEL` (`TerminalProcessor::setFinderReport`). Status 0 is
      accept, 1 is no match, and 130 is interrupt (`jam_FinderComponent.h:56-63`).
      ARCHITECT asked for *"the most terminal conformance behavior"*: a protocol
      request always gets its reply. The `sink` row is internal to ctrl+f, which
      sets `sink=open` and gets no reply. With the `history` key, an accepted query
      is appended to the file of that name in the `history` folder of EVE's user
      cache directory, beside the `index` folder (`FinderIndex::addHistory`,
      `jam_FinderIndex.cpp:7-8`). A ctrl+f request has no `history` key.
    - State and commands. ARCHITECT: *"all state machine that drives/driven by
      terminal "command" should be registered as non-automatable parameter to
      Model"*; *"all operations/methods from/to terminal registered to
      CommandManager as SSOT callback"*; *"CommandManager functions could be
      triggered by events from Parameter, assigned keyboard shortcut,
      anything"*. A command goes through the `commands` lane and the
      `numCommands` Model row to `EVEView::invokeCommand` (each text editor's `invoke`) on the
      message thread. The `preview` path is a Model row.
    - The `preview` operation is the native image signal. ARCHITECT: *"this also
      open seam for our SKiT API to access via shell script. so it's not hardcoded
      to anything, but universal and generic"*; *"why not just the file as metadata?
      suffice? isnt that better and fit the contract? why would we need the
      bytes?"*; *"what actually signal a CLI send? that should be registered
      parameter. downstream we only react to layout, to paint, etc"*; *"we only want
      images for preview"*. The sender gives the file, and no image byte crosses the
      terminal. The tick stores two Model rows: `preview`, the path, and
      `previewBox`, the cursor plus `width=` and `height=` in cells. Under fzf the
      width and the height are `FZF_PREVIEW_COLUMNS` and `FZF_PREVIEW_LINES`, and the
      default is `100%`. The `images` tree is the one Model of every visible image,
      native and third party: the TextEditor writes it, because `getCellBounds` is
      the one cell map. ARCHITECT: *"Preview only. more precisely PreviewComponent"*;
      *"One component for everything ... paint must be always in a single call"*. The
      view table owns one `jam::ImagePreviewComponent`, and the TextEditor hosts it as a
      child of its content: *"juce::Component hierarchy is decoupled from
      ownership"*. The content paints fills, then the PreviewComponent, then the text
      in `paintOverChildren`, so text shows over the image. The isomorphism with the
      TextEditor: `jam::ImageDocument` is the AST of one file, built once, as
      `AnsiDocument` is, and the decoded frames are its materialisation, as `runs`
      are. An empty path, or a file that does not decode, gives no frames. An erase sequence that touches the box, or a screen change, ends the
      box. This 2026-11-05 ruling replaces *"keep for now, but NOT for native Preview
      (Component)."*
    - SKiT is two-way. ARCHITECT: *"we have always bidirectional read/write
      decode/encode to widely adopted terminal image protocol, that's SKiT is all
      about. not reinventing new pattern but extend it, able to receive if any CLI
      asks for specific protocol such as Sizel, Kitty or iTerm2. but at the point
      where we could handle better, a more BLESSED approach, we always implement
      the best, the fastest, most efficient and most effective approach. since we
      have control end-to-end. the whole stack, encapsulated."*
    - Readback. ARCHITECT: *"not for everything … still under UNIDIRECTIONAL
      contract. for example File Tree widget, might need to send set cwd command
      to terminal."* The GUI writes to the terminal through the input lane only.
12. **Rendering is GUI side.** ARCHITECT: *"the actual "RENDERING" never ever touch
    the terminal itself, but an actual juce::Component widget, always GUI
    side"*; *"image streamed as bytes carried from terminal to widget (message
    thread) is inevitable, but always unidirectional to message thread"*;
    *"decode only carry metadata, and materialisation always at message
    thread"*.
    - The tick reads only an image's metadata: its pixel size and its cell box.
      The grid holds the placement `{cell box, image number}`. The bytes go
      through the `images` lane into the record, with the image's encoding
      (format, pixel size, compression). The lane also carries the text of an
      OSC 52 write and the record of an OSC 8 link.
    - Lanes, each with one writer and one reader: `input` (message thread → tick),
      `commands` and `finderRequests` (shell reports of the tick → message thread),
      `gridEvents` (grid starts → the view), `images` (tick → the record writer) and
      `liveSlots` (tick → the reader of the live rows). `liveSlots` is a `jam::FIFO`.
      The others are `jam::ByteFIFO`.
    - Third-party images: ARCHITECT *"if any application use Sixel, Kitty,
      iTerm2 image protocol EVE will take over"*; *"we dont reinvent new
      protocol, we only take over terminal bytes and render them on actual GUI
      widget, at message thread, with currently exist widely adopted terminal
      image protocol, our default is iTerm2."*
    - Widget only. ARCHITECT: *"I want to enforce the architecture fully widget wise
      on juce::Component native contract. no poking layers. TerminalGraphics lane are
      final alternatives only when it was proven to be only way"*. A terminal image
      shows on the `jam::ImagePreviewComponent` at its cell box. `TerminalGraphics` is not this path.
13. **Reflow is the view's.** ARCHITECT: *"winsize dicated by Viewport available
    space … REFLOW, wrapping or unwrapping are NEVER ever affected by SIGWINCH nor
    winsize. it's always GUI exclusive getLocalBounds() only. winsize is TERMINAL
    DOMAIN."*

## Terminal reports

The tick decodes each report into metadata or a Model row. The dispatch tables are in
`jam/cast/terminal.md` (`## oscFunctions`, `## shellIntegrationFunctions`,
`## privateModes`, `## imageFunctions`). The handlers are in `jam_TerminalProcessor.cpp`.

| Report | Result |
|---|---|
| OSC 0, OSC 2 | The `title` row takes the text. |
| OSC 7 | The `cwd` row takes the raw `file://` URI of the report, without decoding. |
| OSC 8 | A link record goes through the `images` lane. A click writes the `url` row and invokes the `openFile` command. |
| OSC 11 `?` | The reply gives the `background` row as `rgb:`. The view writes that row (`EVEView::styleSheetChanged`). |
| OSC 52 | A write of selection `c` goes to the record, and the `clipboard` row names it. A query (`?`) is not handled. |
| OSC 133 A | The `numPrompts` row counts up. |
| OSC 133 C | The `isRecording` row turns on. The `foregroundProcess` row takes the first word of the command line. |
| OSC 133 D | The `isRecording` row turns off. The `foregroundProcess` and `title` rows clear. |
| DEC 2026 | The `syncOutput` row follows the mode. A hold ends after `syncTimeoutMilliseconds`. |
| XTVERSION (`CSI > q`) | The reply gives the program name. |
| DECRQM (`CSI ? Pd $ p`) | The reply covers mode 2026. Every other mode is "not recognised". |
| Progressive keyboard (`CSI = Ps ; Pm u`, `CSI > Ps u`, `CSI < Ps u`, `CSI ? u`) | Each screen keeps its own flags and stack. The `keyboardFlags` row reports the flags of the active screen, and `TextEditor` passes them to `TerminalKeyboard::map`. The flags hold the two bits that the encoder implements: disambiguate and report all keys. ARCHITECT: *"Wire the protocol"*. |

The Model rows are in `Source/layout/parameters.md`. All EVE state is a Model row, except
the `bypass` host parameter. ARCHITECT: *"there's no \"report\" it's all terminal state. a
Model parameter. its state changes, terminal command is the sole author. Listener react,
always UNIDIRECTIONAL, always SSOT, no copy, no shadow state"*.

- **EVE to the host.** A change of `title`, `foregroundProcess`, `cwd`, `zoom`,
  `shellExited` or `markdownFile` calls `updateHostDisplay` with two flags: `parameterInfoChanged` for VST2
  and AU, `nonParameterStateChanged` for VST3 (`EVEProcessor::propertyChanged`).
  The host then reads the state.
- **The host to EVE.** `setStateInformation` takes a complete state. The `terminal` child
  updates the live terminal rows (`EVETerminalProcessor::setState`). Under END, EVE's tree is
  attached to END's tree. EVE writes a `uuid` row on its model root (one `jam::UUID`). The
  ENAX rule `server` connects EVE's member `connection` (`jam::PropertiesConnection`) on the
  model tree. The connection listens to the tree of `model`,
  so it follows the root that `setStateInformation` installs (`propertiesRedirected`). END
  writes `cwd`, `focus`, `width`, `height`, `mode` and an empty `markdownFile` on the
  attached tree, and EVE reacts to the rows. ARCHITECT: *"enax extension or IPC, CHOOSE ONE
  FOR ALL"*. ARCHITECT: *"ONE LANE, ONE PATH, ONE
  SERIALISATION, SSOT"*; *"when END load EVE, EVE's tree attached to END, now it's END's tree.
  END can listen and do whatever, EVE always synced. that's the contract"*; *"EVE only always
  being told, that's why EVE expose its TextEditor state as a Model parameter"*.
- **Shell start.** EVE opens its shell at the first valid winsize in its Model
  (`EVETerminalProcessor::prepare`). A release of the plugin by the host does not close the
  shell (`EVETerminalProcessor::releaseResources`). When the Model has no `cwd`, the shell
  starts in EVE's own start directory (`ShellIntegration::getStartDirectory`, called by
  `EVETerminalProcessor::openTTY`), and the EVE config is the only config. ARCHITECT:
  *"no fake cwd"*; *"must be deterministic"*. Under END,
  END writes the start directory of a new pane on the lane, before the size. Under END, EVE
  writes no editor size (the ENAX rule `size`), so the first valid winsize comes from END's
  size. ARCHITECT: *"eve has its own config. nothing about that
  changed whatever the host is"*.

## Components

| Component | Position | Job |
|---|---|---|
| **Terminal** | center core | Renders the content SSOT + active grid; input → PTY |
| **FuzzyFinder** | ephemeral dropdown at the active prompt | `jam::FinderComponent` in a `jam::PopupMenu`: a `jam::MatrixComponent` of `SearchPane`, `ListPane` (`DirectoryListComponent`) and `PreviewPane`; fzf search and Finder browse |
| **Preview** | the FuzzyFinder right pane, or in the terminal cells | images (SKiT decoder formats), Markdown (`StyleMarkdown`), read-only text/code, and styled file metadata (`StyleTerminal`) |

All Components are peers in the app layout. An ephemeral component comes and goes without
any effect on the terminal Component's content or the decoder on the clock (a message-thread
layout event only).

## Features

### Feature 1: Terminal Session

**Happy path:**
1. EVE launches → spawns the `shell` setting, `<program> <args>`, in a PTY at the terminal Component's cell size. An empty setting gives the platform default: `C:/msys64/usr/bin/zsh.exe -l` on Windows, `$SHELL` (else `/bin/zsh`) on macOS. ARCHITECT: *"why not let user declare explicitly? `<program> <args>`"*; "One row, empty = platform"
2. Bytes flow: PTY → the clock's tick (`EVETerminalProcessor`'s `jam::VirtualDevice`) → decoder → engine rows → history and live FIFOs → TextEditor (message thread) → layout → paint
3. Keyboard/mouse → TerminalKeyboard/TerminalMouse encoders → PTY write
4. Shell exits → the `shellExited` row turns on, and `EVEView` shows `shell exited` in the message overlay; history remains browsable. `EVEView` then invokes `jam::StandardCommandIDs::quit` through its `commandManager`. In standalone that quits the application. In a plugin no target takes the command, and END closes the pane from the row. ARCHITECT: *"`exit` should close END's pane (exit eve)"*; *"standalone eve should exit, close the app. why cant this be SSOT?"*

**Error handling:**

| Condition | User sees | System action |
|---|---|---|
| Configured shell does not start | `shell not found: <program>` in the message overlay | `openTTY` starts the first fallback that opens (Windows: `powershell.exe`, then `cmd.exe`) and writes the program to the `shellNotFound` row. macOS has no fallback: `/usr/bin/login` starts the shell, so a missing program ends as a shell exit. ARCHITECT: "PowerShell, then cmd"; *"still running without fail"* |
| No shell starts | `shell exited` in the message overlay | As on exit: `openTTY` writes the `shellExited` row |
| PTY read error | `shell exited` in the message overlay | Session closed as on exit |

### Feature 2: Non-Destruction (the headline)

1. **Resize / SIGWINCH:** processor resizes the bounded grid and signals the child
   (`TIOCSWINSZ`); the widget re-derives the wrapped layout from logical lines.
   Acceptance: fill session with known content → resize narrow → resize back →
   SSOT and re-derived layout **byte-identical** to the original.
2. **`clear` semantics:** `[AMENDED 2026-11-10]` EVE has no `clear` command.
   `ctrl+l` is a key like any other key in terminal mode: it goes to the program, as
   0x0C, or as CSI u when the program set the progressive keyboard flags. zsh then
   clears the screen and redraws its prompt. ARCHITECT: *"ctrl+l should not erase
   active prompt"*; *"we should adhere to shell SPEC"*; *"Remove the clear
   command"*. ED 2 from a program blanks the live screen.
   ED 3 (xterm "clear scrollback"), which the shell's `clear` program sends
   (`ESC[3J ESC[H ESC[2J`), clears the *view's* scrollback access. ARCHITECT:
   *"clear is erasing history yes"*. The SSOT retains the session record for the
   session lifetime. Alternate screen: app-owned, redrawn by the app per VT contract
   (`PLAN-Grand-Scheme.md` §1 boundary).
3. **Scrollback:** block-resident in memory, bounded on disk by
   `HISTORY_CAPACITY`. The processor owns the record, `jam::Swap`, so
   the record outlives the view. ARCHITECT: *"TextEditor INDEED hold the
   history but already materialised on demand. that's exactly the design. but
   the document SSOT outlives the widget."*
   - The record follows the disk-streaming pattern of an audio reader. ARCHITECT: *"follow
     JUCE pattern, API verbatim? within the adherence into our CONTRACT?"*
     The ring of `jam::TerminalBuffer` carries the history rows. The writer
     drains them and writes each row once to the swap's index and segment
    files (`jam_document/document/jam_Swap.cpp`). The vblank getter
     posts the writer to the processor's own serial context, in every host.
     The getter skips the post while the `syncOutput` row is on. ARCHITECT:
     *"why vblank must be branched? vblank at all build contract are exactly
     the same"*.
   - `[AMENDED 2026-11-10]` One row is one stored line. A wrapped row is its
     own line with the wrapped mark. The writer never writes a stored line
     again, because the reader can read it as soon as the end line includes it.
     The reader joins a wrapped line to the line before it when it builds a
     block. A wrapped row that holds an image placement is stored without the
     mark, so it stays its own line. ARCHITECT: *"Reader joins at build"*;
     *"our architecture is NOT `typical` terminal topology. we preserved history
     faithfully. our rendering layer is COMPLETELY decoupled. audio architecture
     discipline always lock free on terminal (audio thread)"*.
   - The swap keeps the last `HISTORY_CAPACITY` lines. It deletes the index
    and segment files of older lines (`jam_document/document/jam_Swap.cpp`).
   - `[AMENDED 2026-11-19]` This block supersedes the item above. ARCHITECT:
     *"history cap stands, 10k, means 10k line. if incoming data still
     appending, drop oldest. first in first out. i dont understand why we need
     to create new file each time"*; *"let's try with only one file per
     instance then. @carol/MANIFESTO.md 0 rules applied, SSOT, complete AST
     built once cached, memoized, state update is not mutation"*; on the image
     record, *"Images too"*; `/go` on `PLAN-swap-one-file.md` (done and deleted).
     - One swap has one memory-mapped file (`jam::SwapFile`). The file
       grows only at its tail, in extents. Each extent is mapped once and stays
       mapped until the swap ends (`SwapFile::addExtent`).
     - The history lines are records of a ring over extents
       (`jam::RecordRing`). The swap stores two lines for each line
       that it keeps (`storedLinesPerKeptLine`): readers see `capacity` lines,
       and a held read can still cover one more capacity. The index is a ring
       of `2 × capacity` entries (extent, offset). The ring holds at least
       `2 × capacity` records of the row bound,
       `TerminalBuffer::getNumRowBytes()` (`Swap::addLineExtent`,
       `getNumStoredLines`). The writer drops the oldest line first
       (`Swap::writeLine`). Measured with an index of `capacity`
       entries: the held line sat a median of 9,744 lines behind the end line,
       and the writer moved one 256-line block per view job. ARCHITECT, on
       the stages beyond EVE: *"we never choke them, we also never let them
       starve. no yield, no wait"*.
     - A resize that raises the row bound adds one extent. The extent holds at
       least the records that the ring already has, so the number of extents
       grows with the logarithm of the bound (`Swap::addLineExtent`).
       No stored line moves. The row ring keeps its ready history rows through
       a resize (`TerminalBuffer::prepare`). Thus history survives SIGWINCH.
     - A capacity change makes a new index and a new line ring, and empties the
       history (`Swap::setCapacity`).
     - Each live slot records the extent that holds its frame
       (`Swap::slotExtents`). `prepare` adds a live extent only when
       the slot size grows, of at least twice the current extent. It drops no
       ready slot, so no slot changes while the live job reads it
       (`Swap::prepare`, `applyToLiveData`).
     - The image bytes go into image extents. An extent is reused when every
       image in it is released or owned by a line before the first line, and
       no image in it is held (`ImageRecord::getOrCreateImageExtent`,
       `isExtentReusable`, `isReusable`). The first line of this rule is the
       lower of the first line and `heldLine`. The image index is a ring of
       entries that doubles when it is full
       (`ImageRecord::addIndexExtent`).
     - The TextEditor publishes the first image of its image boxes as the
       terminal Model row `heldImage` (`parameters.md`), through a
       `jam::Value` on the message thread (`TextEditor::setImageBounds`,
       `getHeldImage`). The writer reads the raw atomic
       (`EVETerminalProcessor::writePendingData`). It reuses no index entry and
       no extent of that image or of a later image. ARCHITECT: *"AST update is
       parser job. Component always only materialisation. if the the AST
       itself hold layout, reflow, and materialisation need to to write back
       to stored history then it's always TextEditor job. Preview are dumb,
       render only"*; *"no strays variables allowed. if it's state machine
       it's belong to Model parameter"*.
     - The history job of the view publishes the first line that it reads as
       the terminal Model row `heldLine` (`parameters.md`), through a
       `jam::Value` on the message thread
       (`TextEditor::HistoryJob`). The writer reads the raw atomic
       (`EVETerminalProcessor::writePendingData`). It reuses no byte of that
       line or of a later line. The rows that do not fit stay in the row ring
       (`Swap::getNumFreeLines`, `TerminalBuffer::read (int)`).
       ARCHITECT: *"can be as mode parameter no? message thread still use
       Value, other thread can use raw atomic. event driven always. no manual
       state management. it's state update"*; *"Model parameter"*.
     - `[AMENDED 2026-11-19]` This item supersedes the capacity item, the
       image item and the `heldLine` rows item above. ARCHITECT: *"fix this
       sprint. no open risk should be left before we wrap."*; approval of
       `PLAN-swap-risks.md` (done and deleted).
       - Hold order. The view stores the hold (`heldLine`, `heldImage`). The
         job then loads the drop boundary (`firstLine`, `firstImage`) before
         each read. The writer stores the new boundary first, then loads the
         hold, before it overwrites a byte. Every store and load of this pair
         is `seq_cst` (`Parameter::store`, `Swap::setStoredLine`,
         `writeNextLine`, `applyToLineData`).
       - Lines. The writer takes one row at a time (`TerminalBuffer::read (1)`).
         When the hold lies below the new `storedLine`, the row stays in the
         row ring (`Swap::writeNextLine`).
       - Images. The image bytes are records of a second
         `RecordRing`. `firstImage` is the one drop boundary for the
         bytes and the index. Before the record overwrites bytes, it drops
         every image up to the last image whose bytes start in the way, when
         all of them are reusable. On a hold conflict, it restores the
         boundary and places the image at the start of a new extent
         (`ImageRecord::setImageStart`, `addImageExtent`,
         `RecordRing::setNextExtentStart`). A hold below `firstImage`
         protects nothing.
       - Extents. A capacity change keeps the line ring. It keeps the index
         extent when that extent holds `2 × capacity` entries, else it adds one
         of at least twice the entries (`Swap::setCapacity`). Every
         extent source at least doubles its bytes, so the count of extents is
         bounded.
       - Thread. `EVETerminalProcessor::prepare()` and `clearHistory()` run on
         the message thread (`EXPECT_MESSAGE_THREAD`). The VST2 wrapper prepares
         only on `effMainsChanged` (`jam_Vst2Wrapper.cpp:35-43`), never from the
         process callback.
     - `[AMENDED 2026-11-19]` Told workers. This item supersedes the names and
       the boundary storage of the item above. ARCHITECT: *"if
       Terminal<Processor> is analogous to DSP processor (check filter-strip
       with KANJUT), then it should not hold any atomic at all. it should not
       have getter. it should be TOLD by Model (parameter)"*; *"orchestrator
       TELL never ask, dumb workers downstream always being TOLD"*; *"Lane API:
       reads stay"*; approval of `PLAN-terminal-workers-told.md` (done and deleted).
       - Boundaries. `firstLine`, `endLine`, `closedLine`, `lineIndex`,
         `firstImage`, `endImage` and `imageIndex` are rows of the terminal
         Model. The swap and the image record keep plain writer values, and
         report each change through `events`. EVE stores each report with
         `storeValue` (`seq_cst`). The swap and the record hold no atomic and
         no decision getter.
       - Readers. The message thread reads the rows from the `terminal` tree.
         A job thread loads the raw atomic of each row with `seq_cst` after
         its hold store. The in-place reads `setLineData` and `setImageData`
         take the row atomics. `setLiveData` takes the `liveSlots` lane.
       - Grid starts. `firstLine` reaches the view only as the Model row.
         `setGridEvents` drains the grid lane, then drops the grid starts
         below the row.
       - Lanes. EVE owns every cross-thread lane: `input`, `commands`,
         `finderRequests`, `gridEvents`, `images`, `liveSlots`. Each worker gets its lane as an
         argument. Free space and ready count are lane API.
       - Screen. The decoder holds the active screen and tells the buffer
         with `setScreen`.
       - TTY session. `tty` exists only while the session is open. `prepare()`
         opens the clock only for a valid winsize, and opens the TTY only when
         `tty` is empty. `releaseResources()` stops the clock and closes the
         device. The session stays open.
       - Windows console. The console holds the cursor, the winsize, the pen
         and the two console modes. The decoder tells the cursor and the pen
         at the end of each `process()` pass. The winsize goes through
         `ttyResize`, a `jam::SerialContext::Work` on the device context that reads
         the `winsize` row. All tells run on the context of the console
         requests.
       - Names. ARCHITECT: *"set is not only value, it's also data"*;
         *"apply is operational … the body of `apply` are `set` operation"*.
         `apply` stays on lane drains and operations (`applyPendingData`,
         `applyBytes`).
   - The TextEditor is the receiver. A job builds each history block of the swap
     (`Swap::linesPerBlock` lines each) off the message thread, from the tail
     block to the head block. A job builds a resident block again when its line count,
     its open end or its file links changed (`TextEditor::addBlocks`). On the message
     thread, `TextEditor::setNextBlock` lays out at most one block in each step. A
     resize or a font change marks every block, and the steps lay out the blocks one
     at a time, the block at the view first. ARCHITECT:
     *"can we make it always O(1)?"*
   - Full throttle. ARCHITECT: *"the events chain should not be manually
     managed, lock free, wait free, yield free, always full throttle"*. Each
     clock tick reads the PTY until it is empty: a read that returns less than
     it asked for has emptied the PTY (`tty_dev.c:699-705`), so the tick ends
     there. ARCHITECT: *"why failed? what failed? why leave it failed?"*.
     ARCHITECT: *"the full throttle only when it RUNS"*. The ring holds one vblank of
     blocks in transit; `prepareToPlay` sizes it. Input whose output does not
     fit stays in the PTY. ARCHITECT: *"PTY holds the input"*.
   - History is append-only. ARCHITECT: *"history is append-only, clear with
     "clear" command."*

### Feature 3: Scrollback Navigation

- Scroll wheel / trackpad: scrolls the view through history. In TERMINAL mode, new
  output moves the view to the tail only when the view already sits at the tail.
  ARCHITECT: *"user scroll up always win"*. A typed key returns the view to the tail.
  In NORMAL, `G` returns to live tail.
- Keyboard (terminal Component focused): the TextEditor starts in TERMINAL mode,
  where every key goes to the shell. `` ` `` then `escape` enters NORMAL, a read-only,
  copy-only view of the history; `Esc` or `i a I A o O` return to TERMINAL. `` ` `` then
  `v`, `V` or `ctrl+v` enters VISUAL, V-LINE or V-BLOCK directly. In NORMAL:
  `k`/`j` line up/down, `Ctrl+u`/`Ctrl+d` half-page, `gg` top of history, `G` live
  tail, `v`/drag select, `y` yank. TextEditor keeps the vim contract: a yank ends in its
  default mode. The `defaultMode` row of the Model tells EVE's editor TERMINAL. ARCHITECT:
  *"`default` mode is NORMAL, TERMINAL, READER. so returning to `default` with ESC from
  modal state always return to NORMAL, TERMINAL, READER"*. ARCHITECT: *"to make it consistent
  for jam::TextEditor, at TERMINAL mode, with prefix (`) - prefix + esc NORMAL - prefix +
  ctrl +v V-BLOCK - prefix + V V-LINE - prefix + v VISUAL so we are using tmux pattern with
  prefix + vim default keyboard shortcut for parity (at TERMINAL mode). note that this is
  default, generated with table to config, that user can override"*. These words supersede
  the `]` key of *"` + ], TERMINAL modal mode is TextEditor NORMAL"* and *"Enter V-BLOCK"*
  for `ctrl+v` in TERMINAL. ARCHITECT: *"` is bind key to enter TERMINAL modal mode"*;
  *"return to terminal,
  history should not be editable. read only, copy only"*; *"enter NORMAL mode, VISUAL
  mode - yank should immediately back to TERMINAL. not staying in the mode"*;
  *"TextEditor is VIM core parity, functionally. Normal, Insert, Visual must work as
  is, that's the CONTRACT. TERMINAL mode is special mode ... this state belong to its
  owner, its Orchestrator: EVEView"*.
- V-BLOCK: `ctrl+v` enters it from NORMAL and VISUAL. From TERMINAL it is `` ` `` then
  `ctrl+v`, so a program in the terminal receives `ctrl+v`. The selection is a screen
  rectangle from the anchor cell to the cursor cell. `h j k l` step one screen cell, past
  the end of a line and through wrapped and grid rows. Yank copies the cells in the
  rectangle. ARCHITECT: *"ctrl+v rect block should be FREE"*; *"i could not just move to
  any cell"*.
- Mouse: a press sets the cursor and the anchor. A drag enters VISUAL only at 2 cells
  from the anchor. A release in another mode opens the link under the cursor. A program
  that enabled mouse reports takes the mouse first. ARCHITECT: *"dragging in range of 2
  or more cell then start VISUAL and select"*.
- File drop: EVEView is the `jam::FileDragAndDropTarget`. The processor quotes each
  path for the shell and joins the paths with a space. The TextEditor returns to
  TERMINAL and pastes the text, bracketed when the terminal reports bracketed paste.
  The drop sends no Enter. EVEView refuses a drag when a path holds a control byte,
  because the quote does not escape it. ARCHITECT: *"EVEView should be
  FileDragAndDropTarget, dragging file should pasting the pathname to active prompt"*.
- Link click: the TextEditor writes the target to the `url` row and invokes the
  `openFile` command by name. The TextEditor knows no table. ARCHITECT: *"the open file
  must be a registered command, so clicking, jump open, or pressing enter on highlighted
  at LIST mode will call the exact SSOT method of `open file`"*. [AMENDED 2026-11-07]
  ARCHITECT: *"the design is wrong. we dont need LIST mode at all. it's always only OPEN
  mode."* A click and an OPEN label take this path (Feature 4). `shift+enter` on a file in
  the FuzzyFinder takes the same path. ARCHITECT: *"at file open file (known type registered,
  SSOT lane with open file by clicking ls, or OPEN mode)"*. In the fuzzy mode, `return`
  pastes the quoted paths of the selection into the prompt, as a file drop does.

### Feature 4: Finder Layer

[AMENDED 2026-12-01] The canon of this feature is `PLAN-finder-0-tracker.md`, rulings 1
to 29b and 50 to 80. ARCHITECT: *"current understanding is the CANON moving forward"*;
*"my rules here supersed all. finder design exactly like we discuss now."*

**cwd tracking:** shell integration emits OSC 7; EVE updates `cwd` in the Model.

**Path form:** the file URI is the transport form. The internal form is the path that `jam::File` takes natively: `C:/Users/x` on Windows, `/Users/x` on macOS. Each shell sends a conforming file URI in its own native terms: MSYS2 through `cygpath -m`, PowerShell through `$PWD.Path`. The `cwd` row holds the file URI. A reader gets the path through `jam::URL::getLocalFile`. ARCHITECT: *"`native` implementation always at the very first INPUT to read and very last OUTPUT"*; *"whatever juce implemented as `native` dont fight it"*; *"fix the cause not the symptoms, fix the design, design by contract. unidirectional data flow"*.

**Column lists:** the TextEditor tracks the column lists of the history. ARCHITECT:
*"Left/Right Panel is NOT for ls/eza whatever CLI run as file list"*; *"ls can be
clicked, but this should not be exclusive to list above active prompt."*; *"we should
track as TextEditor state, whether there are "column list" exists on history"*; *"by
default it always starts to show hyperlinks on for latest column list, but by entering
let say LIST mode we could then traverse to shift the the "selected" active column list
that we can operate OPEN mode, or clicking. the indicator is the hyperlinks
(underline)"*.
LIST mode in this quote is superseded by OPEN mode (**OPEN mode** below).
1. A column list is *"Any block with real files"*. The filesystem decides, against the
   `cwd` row of that block. No rule names a program.
2. A grid entry is one candidate. Any other line is one candidate, then each of its
   words. A range that holds an OSC 8 link stays as it is.
3. [AMENDED 2026-11-07] Links cover the whole history. ARCHITECT: *"links always active
   for whole history content including url, i dont think current url links works"*.
   Each entry of a finished output block that names a real file gets a link and an
   underline. A word with a web scheme gets a link. The `cwd` row of each output block
   decides the file.
4. A click opens the entry through `openFile`.
5. A click on a directory takes the `directory` row of `## open with`: `cd`.

**OPEN mode:** [AMENDED 2026-11-07] OPEN is the only link mode. ARCHITECT: *"the design
is wrong. we dont need LIST mode at all. it's always only OPEN mode."*; *"user can enter
OPEN (jump) mode, this is similar to vim jump flash (?) so each file gets one character
as keyboard shortcut to jump and open immediately"*.
1. `` ` `` then `o` enters OPEN. ARCHITECT: *"show each openable file from its filename
   unique chars a-z, A-Z, so 52 possibility `per page`, tab to cycle the page (look how
   endless did this)"*. ARCHITECT: *"`active` column list to OPEN and cycle ALWAYS 1, the
   selected only. tab cycle only on `active`"*. Each link of the active column list shows
   one label: a char of its file name that no earlier link of the page holds. The first
   char comes first. A link with no free char starts the next page.
2. A label key opens its link through `openFile`, and the mode returns to TERMINAL.
3. `tab` moves to the next page of labels of the active column list. A key that is not a
   label runs the rows of the mode, so `escape` returns to TERMINAL. The mode consumes
   every key. Links do not depend on OPEN. ARCHITECT: *"LINK(s) should be enabled always
   for the entire history"*.
4. The active column list is the first list above the active prompt. ARCHITECT: *"active
   selected column list is not what exactly above active prompt, but always first FOUND
   above active prompt in history"*; *"OPEN mode `active` block always starts from latest
   (bottom), found column list above active prompt, so marking `active` column block
   always n-1 of num column list block found in history. -1 means no column list"*;
   *"active column list, updated and back to n-1, when there's new column list being
   added from terminal. so it always from latest to oldest, bottom to top."*
5. [AMENDED] ARCHITECT: *"ctrl+shift+j/k for navigating blocks are inverted, j should be
   down, k up"*. `ctrl+shift+j` (`listDown`) moves to the newer list below, and
   `ctrl+shift+k` (`listUp`) moves to the older list above. The view scrolls to the active column list. ARCHITECT: *"switching enable
   column list affects scroll, so it automatically scroll to "active" selected column
   list"*.
6. The selection shows only in OPEN. ARCHITECT: *"active selected column only for OPEN
   mode"*.

**FuzzyFinder** [AMENDED 2026-12-01]: the tracker rulings 50 to 80 replace the Finder widget
rulings 30 to 49.
1. ARCHITECT: *"ctrl+f to open modal component at active prompt"*.
2. Host. ARCHITECT: *"isnt this just ephemeral ComboBox?"*; *"we also have our own PopupMenu
   wrapper, since take over chrome with glass, already cross platform. used by Selector IIRC"*;
   selection *"jam::PopupMenu (Recommended)"*. Keys in the menu: *"this ours, what stopping us to
   set not to ignore keypress?"*. Style: *"it must be using the SSOT Style, StyleTerminal? be
   careful with this is logical pixel, the exact same Style used by tit for monospaced cell"*.
   Layout: *"what did you not understand about our Finder is fzf parity feature?"*: the menu
   opens at the prompt row, the list is on the left half, and the preview is on the right half.
   - [AMENDED 2026-12-25] The menu is a child component of the EVE root
     (`PopupMenu::Options::withParentComponent`, `EVEView::showMenu`). It has no window of its
     own and no glass, so it fills its background with `popupMenuBackgroundColourId`. It stays
     in the bounds of EVE: ARCHITECT: *"this is too wide, must be `inside` EVE bounds, with
     inner padding (STYLE DRIVEN from css)"*. Its width is the smaller of two values: the root
     width less two times the window `padding` of the theme, and the limit that a menu has in its
     parent. That limit is the parent width less two times `popupMenuBorderSize`, less
     `PopupMenuWindow::displayEdgeMargin`. ARCHITECT:
     *"contract: JUCE PARITY. IDENTICAL API, DROP IN REPLACEMENT."* A menu window ignores the
     key presses, so a component in a menu window cannot hold the keyboard focus.
3. ARCHITECT: *"2 mode, typing search bar like fzf, and browsing file tree like Finder"*.
   - Finder mode: *"when nothing typed, empty search bar, 2 pane split act like mini
     finder. left side parent hiearchy file tree, right side cwd"*; *"only when left side is
     cwd or deeper hiearchy, right side becomes preview component"*.
   - Fuzzy finder mode: *"at fuzzy finder mode (inset, search bar not empty), left pane file
     list filtered, right side Preview Component exactly like fzf"*; *"from cwd recursively
     to deepest hierarchy"*.
   - [AMENDED 2026-12-22] ARCHITECT: *"Finder has 2 mode. Fuzzy and Finder. Fuzzy is default
     parity UX as fzf. Finder we can browse."*; *"`esc` is Finder mode, `i` (insert) is fuzzy
     mode, type to filter. dismiss only at Finder mode, so manual dismissal is double esc as
     default."* Each request opens the finder in Fuzzy mode.
   - The host gives the modes. ARCHITECT: *"dont hardcode Fuzzy or Finder to FinderComponent.
     the content could be dynamically created from anywhere, any data, index is exact same
     contract. but the the list is not always file from cwd."* `EVEView::addFinder` sets the
     `mode` and `defaultMode` rows, and gives `jam::FinderComponent` the pane that each mode
     focuses. A request with a `source` shows its lines as they are, with no parent row and
     no hidden filter.
4. ARCHITECT: *"search bar IS fzf. eve finder IS fzf. only different on representation."*;
   *"both could be exactly implemented on one SSOT design"*. The file tree shows its entries
   in the order that its caller gives.
5. Keys. ARCHITECT: *"hjkl no navigate, i (insert mode) focus to search bar to type"*;
   *"shift+enter at directory is cd to that directory, at file open file (known type
   registered, SSOT lane with open file by clicking ls, or OPEN mode)"*. Each key is a row of
   the one key sheet: *"which ever component get keyboard focus, win the map, win the key"*;
   *"finder is always ephemeral, always at front, always want focus, always want keyboard,
   it's always win"*.
6. Dropdown. ARCHITECT: *"Pane is Viewport, menu like, dropdown (combo box?) direction could
   be up or down, according to active prompt position. default down."*; *"Dropdown content
   size to show could be set by user config, wither number (rows) to cap, or auto"*; *"auto
   means, when space available show maximum deepest num files currently browse at"*.
7. fzf is a reference only. ARCHITECT: *"reminder reference only to learn isomorphic, logic
   business, never byte-to-byte translate"*.

**Open-with (configurable CLI):** the `## open with` table of the config maps an
extension to a value. A row with no extension in its key matches a file name, such as
`makefile`. The `any` row gives the value of every key that the table does not name,
and the table takes any key. ARCHITECT: *"even endless could freely add any open with
by extension to its config"*; *"Free rows: change jam"*.

| key | value |
|---|---|
| `.cpp` | `nvim` |
| `any` | empty |

1. A value that names a registered command runs that command.
2. An empty value opens the file with the system default application.
3. Any other value is a shell command with the quoted file as its last argument. The
   TextEditor returns to TERMINAL, and the command runs by a write to the terminal PTY
   (visible, honest — the user sees what ran).
4. While a program runs in the terminal, a shell command value opens the file with the
   system default application. ARCHITECT: *"Use the system default app"*. A path with a
   control byte takes the same route, because the quote does not escape it.
5. A target that does not exist shows `open with: no file '<name>'` in the message
   overlay.
6. A target that is not a local file opens in the browser.

**Preview family** [AMENDED 2026-11-07]: ARCHITECT: *"what actually current
PreviewComponent is ImagePreviewComponent"*; *"PreviewComponent content then could be
contextual: FilePreviewComponent, MarkdownComponent, ImagePreviewComponent, PdfComponent
etc"*. `jam::PreviewComponent` holds the content. `jam::ImagePreviewComponent` shows the images.
`jam::TextEditor` replaces `MarkdownComponent`. ARCHITECT: *"MarkdownComponent could be
deleted"*; *"TextEditor now serves as the SSOT of Text rendering widget. setReadOnly
(true), becomes preview widget."*; *"images, including mermaid now delegated to
ImagePreviewComponent, TextEditor only holds the layout"*. Each `MarkdownComponent` below
names the read-only `TextEditor`.
[AMENDED 2026-12-03] ARCHITECT: *"TextEditor now serves as the SSOT of Text rendering
widget. setReadOnly (true), becomes preview widget FOR MARKDOWN, StyleMarkdown"*;
*"TextEditor now serves as the SSOT of Text rendering widget. setReadOnly (true), becomes
preview widget FOR code with monospace, StyleTerminal."*; *"IF you can ensure, the
rendering ALWAYS INSTANT, never block message thread"*; *"text is text, layout is layout,
everything IS IDENTICAL, SSOT. the only difference is: LookAndFeel."*
- Every document reaches the `TextEditor` through `setDocuments`, as documents of at
  most `DocumentLoader::linesPerDocument` lines. A markdown block that is
  longer stays in one document. `jam::DocumentLoader` builds them off the message
  thread, for the preview and for the markdown panel.
- The preview shows the content on top and the metadata under it
  (`FilePreviewComponent`).
- ARCHITECT: *"probably the metadata rows could use MarkdownComponent with frontmatter?
  we dont need to reinvent nor handrolling anything"*; *"no. only metadata. no tags."*
- Metadata is free data. ARCHITECT: *"frontmatter should be free to add/config, what
  type of metadata we want to use/show, from as itself a metadata, it's all just data
  key/value properties, including its icon"*; *"colourId better, the data is free.
  closed table mean the slots fixed but still configurable for any svg / codepoints just
  like colour and font"*.
- Images: the image, with the metadata under it.
- Text/code: the documents of the file in a read-only `TextEditor` with `StyleTerminal`,
  with the metadata under it. The text has no fence. A preview reads at most
  `DocumentLoader::maxPreviewBytes` of the file.
- Markdown: the documents of the file in a read-only `TextEditor` with `StyleMarkdown`,
  with the metadata under it. The preview has the same byte limit.
- Binary: the metadata only.
- Mermaid: the `TextEditor` draws the image of a diagram only for a visible box
  (`TextEditor::setDocumentImages`), and the `ImagePreviewComponent` paints it.

**Preview is one component** [2026-10-30]. ARCHITECT: *"Preview need component,
not inlined. Because we also want gif to be animated, that's need timer."*;
*"the component could be SSOT, exactly ONE path, on API, only differs what
dictate the layout, and what command tell them to be visible."*
- `jam::ImagePreviewComponent` materialises every image source: a file path (the
  native signal) or a record image (a takeover). One vertical-blank clock plays and
  loops every GIF. Each image fits its box with the aspect ratio kept. It calls
  native JAM graphics API only.
- Markdown: ARCHITECT *"opening md from ls is telling View to load md and render
  Markdown like current whelmed render the harness, it's always read-only
  anyway"* — a read-only `jam::TextEditor` (registered as `Id::markdown`,
  `EVEView::registerViewComponents`) as a full-view sibling of the terminal TextEditor.
  `jam::DocumentLoader` reads and parses the whole file off the message thread.
  `EVEView::addMarkdown` gives its documents to `setDocuments`. The previous view
  stays until the documents arrive.
  ARCHITECT: *"MarkdownComponent basically done, tested, so we only need to wire
  the event driven mechanics"*.
  [AMENDED 2026-11-07] ARCHITECT: *"MarkdownComponent serves the same contract, if
  it's being called by open with, reset, addAndMakeVisible, toFront of TextEditor, so
  terminal actually still active in its backround, until user close the component with
  cmd+w (same shortcut with closing panel) BUT this must always WIN when there's
  Markdown file opened"*; *"cmd+w should be MarkdownComponent (full panel) `exit`."*;
  *"a gui Style for actual Markdown preview, this is how whelmed rendered"*.
  1. The `.md` row of `## open with` names the `markdown` command, so `openFile`
     runs that command, also while a program runs in the terminal.
  2. The command writes the path to the `markdownFile` row of the terminal tree. An
     empty row means closed. The view reacts to that row.
  3. The view creates the component on demand, in front of the TextEditor. The
     component takes the keyboard focus when EVE holds it. The component state holds the `panel` mode
     only while the component exists, so the `dismiss` row (`cmd+w`) matches only then.
  4. `dismiss` writes the empty row. The view destroys the component, and the
     TextEditor takes the focus when EVE holds it. The terminal path does not change.
  5. Under END, END takes `cmd+w` first and reads the row from EVE's tree, which is
     attached to END's tree (`Session::getTerminal`, `EditorView` `closeTerminalPane`). ARCHITECT:
     *"cmd+w should close whelmed first."*; *"EVE could have parameter if whelmed is
     opened, END always know its chilren state"*. A non-empty row: END writes the empty
     row. An empty row: END closes the pane. A shell exit closes the pane directly.

### Feature 5: Ephemeral components

[AMENDED 2026-11-07] The side panels are gone. ARCHITECT: *"left/side panel as previously
planned as ls side panel idea discarded."* The read-only `TextEditor` takes the place of
`MarkdownComponent`. ARCHITECT: *"all project using MarkdownComponent migrated. runtime
behaviour must be identical. we only swap the Component"*.

- ARCHITECT: *"reminder juce::Component hierarchy is not the same with ownership.
  completly different."*; *"EVEView could have pointer of FinderComponent,
  PreviewComponent, MarkdownComponent, (future PdfComponent) for example"*; *"those
  component always ephemeral driven by EVE's Model state. can be created anywhere,
  anytime"*.
- An ephemeral component is a layout event only — the reader thread stays untouched,
  and the terminal keeps its winsize (nothing destroyed).
- [2026-11-05] ARCHITECT: *"i actually think Preview should be the first to
  implement CORRECTLY, and wire thorugh the whole terminal protocol"*. This
  replaces the 2026-10-31 ruling *"NO PREVIEW COMPONENT"* and the 2026-10-30 Preview
  column in EVEView. One `jam::ImagePreviewComponent` is a child of the TextEditor
  content, and text paints over it. It paints every visible image in one call.

### Feature 6: Configuration

- Markdown tables + CSS, CAST conventions (colour + appearance custom properties;
  data tables for keymaps, open-with rules, shell, fonts; `EMBOLDEN` is off by
  default; `HISTORY_CAPACITY` is 10000 (lines of terminal history that the record keeps); EVE bundles Display Mono, the Display Sans and Display Sans Mono
  faces of the markdown text, the Nerd Font symbol face and the two Noto
  faces, so icons and symbols render with no system font. The complete list is
  `project-info.md`, `## layout glob`, row `symbols`. Markdown text takes the `--text`
  rows of `style.css`, and markdown code takes the `--textMono` rows. The Display Serif
  faces stay in the bundle, because a theme on disk can name them. ARCHITECT: *"eve should
  bundle nerd font, just like endless with display mono. it should work OOTB"*;
  *"we only need to include noto as binary, exactly like how other fonts carry"*;
  *"emoji/icons etc are EVE contract, not Display Mono contract"*. The emoji face
  answers only an emoji-presentation codepoint. ARCHITECT: *"definitely wrong
  logic. a wrong SSOT abstraction"*. A fallback glyph takes the em of the run face,
  and a Noto text symbol fits its cell through the `GlyphConstraint` table. ARCHITECT:
  *"icons/mono emoji scaling is off"*; *"why not just fit and obey its codepoints
  width"*. A fallback glyph that has no cell box, and whose own advance is more than
  its cell, takes the horizontal scale that makes its advance equal to the cell
  (`GlyphArrangement::getHorizontalScale`). A proportional atom takes no scale.
  ARCHITECT: *"without Display's own dashes, the fallback must be correct first"*.
  A cluster with U+FE0F takes two cells, a cluster with U+FE0E takes one, and
  a mark draws on its base. ARCHITECT: *"emoji should be wide, not narrow cell"*. On
  macOS a system face takes its glyph outline from CoreText, on the screen and in a
  PDF. ARCHITECT: *"we delegate what native OS supplies"*)
- `ligatures` (`display` table, bool, default true) switches the ligature glyphs
  of the mono font (`Source/layout/default-eve.md`, `jam::StyleSheet`).
- `--kerning` (custom property of the `mono` `@font-face` rule in
  `Source/layout/style.css`) adds the font height times the factor to the
  mono cell width (`StyleSheet::setMonoFont`).
- Both rows hot reload: the new style reaches `TextEditor::styleSheetChanged`,
  which lays the view out again.
- Parse error at launch: EVE starts with defaults and shows the validation message in
  `EVEView::messageOverlay`; never fails to launch

## State Model

The content SSOT is the terminal wire bytes. `AnsiDocument` parses them into a
`jam::Document` of `Id::line` elements, each carrying `Id::cells`.
- **Ownership:** `EVETerminalProcessor` owns the decoder
  (`jam::TerminalProcessor`), the row ring (`jam::TerminalBuffer`) and the
  record (`jam::Swap`). ARCHITECT: *"GUI is ephemeral … gui only
  materialisation, on demand"*.
- **Rows:** a row's atom count is its content end. A scrolled line enters the
  ring empty; nothing clears a full row width.
- **History and live, split at OSC 133 D.** ARCHITECT: *"history is everything
  after OSC 133 D"*. Every row up to the last OSC 133 D is history: the prompt,
  the command line and its output. The active prompt after it is the live buffer.
  ARCHITECT, on the example: *"--- history ends here --- OSC 133 D here"*;
  *"--- ACTIVE PROMPT below always live buffer"*.
  - The OSC 133 D mark is a terminal command with a callback in the decoder's
    shell integration table. ARCHITECT: *"must be event driven, just like the
    foundation we have built in previous sprints, this is just another terminal
    command we need to register, and assign the callback"*.
  - On the normal screen, the callback scrolls the screen up by the cursor row,
    so each row above the cursor becomes a history row, and the cursor row
    becomes the top row. The alternate screen keeps its rows.
  - The marks come from EVE's own shell integration, from the TTY bytes. No
    rule names a prompt framework. ARCHITECT: *"CLI is CLI, OSC 133 is
    deterministic"*.
- **Saved cursor.** The decoder keeps one saved cursor and one saved pen for each
  screen (`savedCursors`, `savedPens`). A nested `?1049h` saves into the
  alternate slot, so the normal slot keeps the position that the first `?1049h`
  saved. Each `?1049l` restores the normal slot. A CLI that opens an editor on the
  alternate screen thus returns to its own cursor. ARCHITECT: *"edit in nvim with
  ctrl+g, going back to claude code the history is broken"*.
- **Resize.** ARCHITECT: *"dont conflate about 2 size. Window size (component
  size) and winsize (tty side)"*; *"sole author of ALL is Window size"*.
  1. The GUI side, on the message thread: the window resize reaches the
     TextEditor, which reflows the history at its width.
  2. The terminal side: the TextEditor writes the packed `jam::TerminalWinsize`
     to the `winsize` row of the Model lane. EVEProcessor hears the row on its own
     `model.state` listener and tells the chain `prepare()`. ARCHITECT: *"must be
     UNIDIRECTIONAL, one flow, one path"*. `prepare()` is a setup change of its driver, `jam::VirtualDevice`, in
     this order: stop, open, start. `audioDeviceAboutToStart` prepares the grid
     and sends `TIOCSWINSZ` and `SIGWINCH`. ARCHITECT: *"VirtualDevice is our audio
     drivers"*; *"then just reset at sigwinch? winsize changed, prepare whatever"*.
  - ARCHITECT: *"resizing can call SIGWINCH, clear live buffer, realloc, then
    redraw active prompt, whatever it needs to be done as tty, history should be
    UNAFFECTED"*. `[AMENDED 2026-11-10]` A prepare keeps the screen rows whole. A
    row is not cut to a narrower grid. On the normal screen, when the cursor row
    is below a lower grid, the top rows go to history until the cursor row is the
    last row of the grid. On the alternate screen the rows that the
    lower grid cannot hold are dropped, and their images are released. A grid
    change blanks the live screen only while a prompt is active, and the shell
    redraws that prompt on `SIGWINCH`. With no active prompt, such as a running
    program or a new pane before its first prompt, the rows and the cursor stay.
    ARCHITECT: *"Clear only at a prompt"*; *"ctrl+l should not erase active
    prompt, nor resize (because creating new pane) not clearing whatever on live
    buffer because there is no active prompt yet"*; *"No cut"*; *"No, drop
    them"*.
  - ARCHITECT: *"history only clear, when user explicitly call command
    `clear`"*.
  - **Final stop only.** ARCHITECT: *"why dont we make resize always coalesce,
    FINAL STOP only. - resize > pixel > cell > winsize always UNIDIRECTIONAL"*;
    *"what about Component::Listener? EVEView orchestrate"*.
    1. The standalone window forwards `resizeStart` and `resizeEnd` to the
       constrainer of the editor. EVEView is that constrainer.
    2. EVEView writes `Id::isResizing` to the component state of each
       TextEditor. The TextEditor sets it false when it binds.
    3. The TextEditor computes the winsize from the cells of its own bounds, less the
       thickness of the scroll bar (`TextEditor::setWinsize`). The status bar and the
       alternate screen do not change it. The TextEditor writes the winsize only while
       `isResizing` is false, and only when the winsize is valid.
    4. The Model `winsize` row has no default. `EVETerminalProcessor::prepare` opens the
       TTY only with a valid winsize, and `audioDeviceAboutToStart` prepares the grid.
       ARCHITECT: *"Amend SPEC (Recommended)"*.
       A fresh start has no valid winsize until a layout writes one. The view
       builds the TextEditor with its gate open (`TextEditor::bindToModel`), and
       that first write forks the shell. A restored state forks at the restored
       size. Each later size goes through the final stop.
    5. A frame change from outside the window, such as a window manager, runs no
       `resizeStart`. EVEView coalesces it: when its timer runs or the gate is
       open, `EVEView::resized` closes the gate and starts the timer again, before
       the layout. The timer runs `resizeEnd`, which is the final stop. A live
       resize holds the gate with no timer, so `resized` adds nothing. ARCHITECT:
       *"Both (Recommended)"*.
    6. The host is the sole author of the editor size. Outside END, the processor
       gives the default of the `width` and `height` rows at construction, from the
       `size` row of the display config: *"default fallback carried by binary and user
       can override, disk always win. but when hosted on END that values are
       ignored"*. Under END, the ENAX rule `size` replaces that write, so the rows stay
       empty until END writes them.
       A host sizes the editor through the plug-in editor contract (`setBounds`); it
       never writes the rows through `setStateInformation`. `EVEView::resizeEnd`, the
       final stop of a resize, writes the size the editor has into the rows, with no
       host-type branch, as EVE commit 0ea0fb4 did. The saved state carries the rows,
       and the host saves it. ARCHITECT: *"sole author of winsize is WINDOW, downstream to
       eventually reach winsize"*; *"at END as the host, sole autor is END"*;
       *"already deterministically solved in the past commit. probably wrong
       implementation but the principle HOLDS"*.
  - **Active prompt anchor.** ARCHITECT: *"clear: draw active prompt at 0"*.
    While a prompt is active, a prepare puts the cursor at home
    `[AMENDED 2026-11-10]`. The shell redraws its prompt there on
    `SIGWINCH`. For oh-my-posh, the user's zshrc repaints the prompt in
    `TRAPWINCH`. The zshrc arms that trap at the first prompt, because
    `_omp_status` has no value before the first `_omp_precmd`. ARCHITECT:
    *"Both (Recommended)"*.
  - **Column reflow.** A column grid in history reflows at the TextEditor width
    (the column reflow plan, done and deleted, END `carol/SPRINT-LOG.md:186`). ARCHITECT: *"no hardcode about ls nor eza"*.
- **Record:** `Swap` writes each history row once to its index and
  segment files (`jam_document/document/jam_Swap.cpp`). It writes the live frame to a
  two-slot live file through a FIFO (`:50-71`). `jam::History` reads
  both stores into the documents of the TextEditor
  (`jam_document/document/jam_History.cpp:109-128`, `:314`). `prepare` starts a
  new live file and drops a ready slot of the old one (`:25-37`).
  `[AMENDED 2026-11-19]` This item supersedes the record item above. The swap
  writes each history row once, as a record of the line ring in the one swap
  file, with one index entry (`Swap::writeLine`). The live frame goes
  to the two slots of the live extent through a FIFO
  (`Swap::setLiveLines`). `jam::History` reads each line in
  place through `Swap::setLineData`. `prepare` keeps the live
  extent when the slot size does not grow, and drops a ready slot
  (`jam_document/document/jam_Swap.cpp`). Rulings: Feature 2, item 3, block
  `[AMENDED 2026-11-19]`.
- **Pull:** on each vblank of its display (`jam::VBlankAttachment`), the
  TextEditor calls the view getter. The getter gives the swap. The
  TextEditor installs each finished history block job
  (`Swap::linesPerBlock` lines each) and the finished live block job, then
  sets the content size, then scrolls to the tail in terminal mode when the view sat
  at the tail before the update (`TextEditor::addBlocks`). Then
  `TextEditor::setNextBlock` lays out at most one more block.
- **Layout state** (advances, rows, row heights) lives on each line as value
  data.
- **Geometry:** the TextEditor keeps one `Document::Index` for each resident
  history block and one for the live document, with their glyph runs and
  decoded images. It also keeps the line count of every history block. One
  cursor line space covers the history lines, then the live lines.
- **Scroll:** the viewport shows a whole number of rows. `resized` sets the
  viewport height to the pixel height of the cell rows that fit. The scroll position
  is the view position of the viewport, in pixels. `getRowOffset` gives the distance
  from the top of the first visible row to the view top, and the content paints
  shifted by it. At the tail the offset is 0. In TERMINAL mode, new output keeps a view
  at the tail there, and it does not move a view that the user scrolled up. The wheel goes to the mouse encoder first; otherwise the viewport
  scrolls it.
- **Read only:** the history is not editable. ARCHITECT: *"return to terminal,
  history should not be editable. read only, copy only"*.

The editor mode, `mode` (a `map::EditorMode` key: 0 `normal`, 1 `visual`, 2 `terminal`,
3 `open`, 4 `reader`), exists only as the `mode` Model row, with the default `terminal`
(`Source/layout/parameters.md`). `layer` and `sequence` are Model rows on the same tree.
ARCHITECT: *"why copy? no copy allowed"*. The key 5 `panel` belongs to the markdown panel
node. The keys 37 `finder` and 38 `fuzzy` belong to the finder state of the FuzzyFinder.

The visual shape, `visualMode` (a `map::VisualMode` key: 0 `character`, 1 `line`, 2 `block`,
3 `none`), is the Model row beside `mode`. It is `none` outside visual mode. A write of a shape
enters visual mode: the editor sets the cursor and the anchor for the present mode, then writes
`mode`. A key and a host use the same write. A key that repeats the present shape returns to the
default mode. A host write of the present shape changes nothing.

[AMENDED 2026-11-07] ARCHITECT: *"its NORMAL, VISUAL (block, line, etc), TERMINAL are the
canon"*; *"but we can register arbitrary MODE, with callback."*; *"the usage of Status bar as
modal exactly the same. but EVE as owner could wire extra MODE and register the callback"*.
Under END: *"EVE gives rows to END"*.

The rest of the editor state is the TextEditor's component node in the
plugin state, from `AudioModel::getOrCreateComponentState (componentID)`: `cursorLine`, `cursorColumn`,
`cursorWantedColumn`, `anchorLine`, `anchorColumn`, `numRepeats`, `numOperatorRepeats` and
`pendingOperator`. The host serialises this node with the rest of the plugin state.

`TextEditor` is a `jam::Properties::Listener` of both trees. Its `propertyChanged`
dispatches the changed property through a `Function::Map`.
`TextEditorStatusBar` binds the same two trees. It shows the mode and the
`line:column` ruler in `normal`, `visual` and `open` mode. The left segment holds the mode in
bold, and the right segment holds the ruler. A visual label is `VISUAL`, `V-LINE` or
`V-BLOCK`. Its colours are EVE's, in `Source/layout/style.css`, block `.appearance` (`:67-73`): one colour id for each
shown mode, the label text, the ruler segment, the ruler text, and the bar. ARCHITECT:
*"NORMAL, VISUAL, INSERT, etc could have its own unique colour, while the text colour
remains contrast"*; *"visual line should be V-LINE not VISUAL LINE, as V-BLOCK not
VISUAL BLOCK"*; *"remove the unused END's colours. add to EVE"*.

The unnamed register is `jam::SystemClipboard`.

`TerminalModel` no longer exists — the class is deleted. The video lane
(`TerminalVideo`, `CellFifo`, `Row`) is deleted with it.

### Terminal state machine (the Model lane)

The terminal state machine is a `jam::Model`. `EVETerminalProcessor` owns it,
in the shape of endless (`terminal::Model : jam::Model`, `endless/Source/
terminal/Model.h:17-28`). ARCHITECT: *"you could learn how endless manage its
terminal state machine … factually raw bytes test beats all terminal in
comparison"*.

- **Schema.** `Source/layout/parameters.md`, table `## model`, columns
  `id`, `type`, `max`, `default`, `runtime`, `description`. `jam::ModelLayout` (jam_data_structures) reads it,
  the sibling of `jam::ParameterLayout` for `parameters.md`.
- **Rows.** The rows are the table `## model` of `parameters.md`.
  ARCHITECT: *"everything should
  be Parameter, no strays ana manual state management allowed"*. `cursor` is one int: `jam::Cell::Point::pack()`, so the line and
  the column change together. `cursorShape` is a key of `map::CursorShape`, from
  `CSI Ps SP q`. In TERMINAL, the caret paints a block, an underline, or a bar from this
  row. A blink key paints as its steady key. ARCHITECT: *"block char only at normal mode,
  entering insert mode it changed to | pipe cursor by default following nvim"*.
- **Producer.** The decoder (`jam::TerminalProcessor`) keeps its working state
  and fires one event per value at the end of each drain. The owner's handlers
  write the Model with `storeValue`: an atomic store and a dirty mark. The
  write takes no lock and allocates nothing. It sets a pending flag and wakes the message loop. A one-time
  binding of each parameter measured 3.3 s slower on the 100M run
  (2026-10-29: 1:07.39 against 1:04.18), so the handlers keep `storeValue`.
  ARCHITECT: *"regression is FACTS"*.
- **Flush.** The Model mirrors its dirty rows to its tree on the message thread. A store
  triggers the async update of the Model, and a one-shot timer limits the flush to 120 Hz
  (`jam::Model::handleAsyncUpdate`).
  `getStateInformation` copies the state with `Model::copyState`, on the message
  thread. The plugin wrapper moves a host save and a host load to that thread
  (`PluginWrapper::saveState`, `PluginWrapper::loadState`, through
  `MessageManager::callSync`), so only bytes cross threads. ARCHITECT:
  *"Properties are drop in replacement for juce::ValueTree"*.
- **Consumers.** Each text editor binds its own instance's `terminal` row and
  listens to it (`TextEditor::bindToModel`). The caret and the record gate react
  through the editor's property map. The key and mouse encoders read the row
  when an event arrives, and send the bytes through the `terminalInput` chain
  event (`TextEditor::bindToEvents`).
- **Tree.** The Model tree is the `terminal` child of the `jam::AudioModel` state.
  `getStateInformation` writes the model, `model.copyState()`, less the rows that `parameters.md`
  marks `runtime` and less the `gridStarts` child: a preset filters at save. ARCHITECT: *"END as
  whole application including ALL its plugin instance not limited to EVE terminal session
  preserverance is the CONTRACT"*; a preset *"never copy it filters"*. On `setStateInformation`,
  EVE suspends processing. The Model applies the values that the restored `terminal` child holds
  (`jam::Model::setValuesFrom`), as a preset load applies the values it holds, and its tree
  replaces the restored child in the incoming state. Then the `jam::AudioModel` replaces its whole tree, so
  one tree remains. No callback takes part: `jam::PluginEditor` owns `onSetState`. `prepare` resets the
  decoder rows from the decoder: `TerminalProcessor::reset` publishes its state (`setEvents`),
  and the Model flushes it on the message thread. A host saves and restores the whole state only; it never reads or writes a row
  inside it (Architecture Constraints). ARCHITECT: *"why we need copy? why we need
  pluginState?"*; *"POKING getState/setState MANUALLY IS NOT ALLOWED. it's ARCHITECTURAL
  CONTRACT GUARANGEED by juce."*

### Cell-bearing element

A Document element that carries `Id::cells` plus layout properties
(`position` — flow or absolute; `left`/`top`/`width`/`height` — in cells or
pixels; `widthClass` lane — mono or proportional) is the unit every producer
emits. ANSI, Markdown, and HTML each emit this unit; the widget renders it.
A non-text element is a Document element too — it is hosted as a child
component through `ViewManager::buildContent`. This contract is written now;
later sprints implement it.

## Keyboard Summary

| Action | Normal | Visual | Terminal |
|---|---|---|---|
| Move left | `h` `cursor left` | `h` `cursor left` | |
| Move down | `j` `cursor down` | `j` `cursor down` | |
| Move up | `k` `cursor up` | `k` `cursor up` | |
| Move right | `l` `cursor right` | `l` `cursor right` | |
| Word forward | `w` | `w` | |
| Word backward | `b` | `b` | |
| Word end | `e` | `e` | |
| Line start | `0` `home` | `0` `home` | |
| Line end | `$` `end` | `$` `end` | |
| Document start | `gg` | `gg` | |
| Document end | `G` | `G` | |
| Half page up | `ctrl+u` `page up` | `ctrl+u` `page up` | |
| Half page down | `ctrl+d` `page down` | `ctrl+d` `page down` | |
| Return to terminal | `escape` `i` `a` `I` `A` `o` `O` | `escape` `i` `a` `I` `A` `o` `O` | |
| Enter normal | | | `` ` `` then `escape` |
| Enter visual (character) | `v` | `v` | `` ` `` then `v` |
| Enter visual (line) | `V` | `V` | `` ` `` then `V` |
| Enter visual (block) | `ctrl+v` | `ctrl+v` | `` ` `` then `ctrl+v` |
| Yank | `y` | `y` | |
| Copy | `cmd+c` / `ctrl+shift+c` | `cmd+c` / `ctrl+shift+c` | |
| Paste | | | `cmd+v` / `ctrl+shift+v` |
| New line in the shell input | | | `shift+return` |
| Enter OPEN | | | `` `o `` |
| Zoom in, out, reset | `cmd+=` `cmd+-` `cmd+0` | `cmd+=` `cmd+-` `cmd+0` | `cmd+=` `cmd+-` `cmd+0` |
| Open the settings | `cmd+,` | `cmd+,` | `cmd+,` |

| Action | OPEN | Markdown panel | FuzzyFinder |
|---|---|---|---|
| Open | label key | | `shift+return` |
| Next page of labels | `tab` | | |
| List down | `ctrl+shift+j` | | |
| List up | `ctrl+shift+k` | | |
| Return to terminal | `escape` | | |
| Close the panel | | `cmd+w` | `escape` in the list |
| Open the finder (from Terminal) | | | `ctrl+f` |
| Tree down, up | | | `j` `k` (and the arrows) in the list |
| Focus the left pane, the right pane | | | `h` `l` (and the arrows) |
| Go into the folder, or open the file | | | `return` in the list |
| Type in the search bar | | | `i` |
| Return to the list | | | `escape` in the search bar |
| Fuzzy down, up | | | `ctrl+j`, `ctrl+k` (and down, up arrows) in the search bar |
| Accept the row | | | `return` in the search bar |
| Mark the row, then move down (request with `multi`) | | | `tab` |
| Previous query, next query (request with `history`) | | | `ctrl+p`, `ctrl+n` in the search bar |

Under END, END's prefix layer takes `o` for OPEN. The hosted EVE drops its own `open` row.

The default keys belong to the command's state owner. The text editor commands
and their keys, modes and layers are one jam table (`jam/cast/gui_basics.md`,
`textEditorKeys`), one row for each binding; zoom is
EVE's (`map::CommandId`). The first key
of a Copy or Paste cell is macOS, the second Windows, so `ctrl+c` still sends
`\x03`. Paste sends the clipboard to the shell, wrapped in the bracketed-paste
markers while the shell sets DEC 2004 (`TextEditor::setPaste`). A row of
`display.md`'s `keys` table replaces the default rows of its command name in the
same mode and layer. A row with an empty mode replaces them in every mode. A row of
`display.md` wins over a default row on the same key (`CommandManager::setKeyPresses`).
A value of one or two characters is matched by text
character and is case-sensitive; a two-character cell (`gg`) is a sequence. A
key description (`ctrl+u`, `escape`) names a non-printing key. `display.md` hot-reloads
the keys. The prefix key (`` ` ``) enters the prefix layer. In the layer, `escape` enters
NORMAL from TERMINAL, and `v`, `V` and `ctrl+v` enter VISUAL, V-LINE and V-BLOCK.
`display.md` lists the prefix key and these four rows, so the user can override each one.
`` ` `` pressed twice types `` ` `` in the shell. Any other key
in the layer is dropped. `sequenceTimeout` (jam default 1000 ms; a `keys` row
overrides it) ends a sequence or a layer. Under END, END's own prefix layer and
`normal` command drive NORMAL through EVE's `mode` Model row, and the hosted
EVE drops its own prefix key and every row of the prefix layer, from the defaults and
from `display.md` (`EVEView::addCommands`, `CommandManager::removeLayer`).
END also tells EVE its keyboard focus through the `focus` Model row; EVE takes
keyboard focus when it turns on, and closes an open finder when it turns off
(`EVEView::registerTerminalEvents`). The finder takes the keyboard focus in the peer of the EVE
root, so the EVE window stays the active window. The finder closes when the application goes to
the background. `commandManager` is EVE's, not `jam::PluginEditor`'s, and
zoom and size are EVE's contract: `zoom`, `width` and `height` are Model rows, `resized` writes no
row, and `resizeEnd` writes `width` and `height` at the final stop. A host sets `width` and `height`,
and EVE sets the size of that axis from the row (`EVEView::registerTerminalEvents`). ARCHITECT: *"it's
still the same tree but adhere to how audio plugin host-client contract"*; *"CommandManager is
EVE's, NOT PLUGIN EDITOR"*; *"no fucking applyGesture at resized(). never call atomic on message
thread. why branching on message thread. this is EVE's CONTRACT. not PluginEditor."*. The TextEditor paints its caret only while it holds the
keyboard focus, and `focusOfChildComponentChanged` repaints it on each change. A pane
paints its focused and unfocused colours from END's theme. ARCHITECT: *"TextEditor
cursor should only visible when it was in focus ... no poking layers, END already
responsible for tracking and forwarding focus to its PANE. full event driven, no manual
state machine management"*; *"backgroundColourId config driven state like focus
outline"*.

**Config.** `display.md` follows END's contract. The binary carries the defaults.
`default-eve.md` gives `display.md` (`PluginEditorLayout::getDefaultSettings`). The one
`Source/layout/style.css` gives `theme.md`: `ConfigDocument::toDocument` makes the document
from the css document of the binary, and `MarkdownWriter::getText` writes it. A valid
disk copy overlays the defaults row by row (`PluginEditorLayout::getSettingsTree`,
`Properties::setValuesFrom`). The front-matter version gates a rewrite of an older file
(`ConfigDocument::getOrCreateFileDocument`); agents never change a version. Every key
is lower-case words; the reader formats it when it creates the row. Each product owns
one `style.css`. In EVE it has these blocks: `:root` holds the named palette,
`.appearance` holds the colour ids and font ids, `.metrics` holds the metrics,
`@font-face` rules give `## fonts`, and `.markdown` holds the overrides of the
markdown TextEditor. A `.DARK` block (`.appearance.DARK`, `.markdown.DARK`) gives the
dark values of its base block. A validation or column error goes to
`EVEView::messageOverlay`, the default stays, and nothing asserts on the disk file.

**ANSI colours.** The cast table `AnsiColours` (`jam/cast/terminal.md`) gives the default
of all 256 indexes (`map::defaultAnsiColours`). `jam::StyleTerminal::registerStyle` sets these defaults
on the `jam::StyleSheet` as indexed colour ids. The `.appearance` block of `Source/layout/style.css`
(`:79-95`) then overrides indexes 0–16 with the keys `--Ansi--colour0ColourId` to
`--Ansi--colour16ColourId`. The other indexes keep the defaults.
Index 16 is blank: alpha 0, so a cell with that background fills nothing, and a glyph
with that foreground takes the default text colour. An application asks for a
transparent background with index 16. Index 0 stays `BUNKER`, so only index 16 is blank.

## Success Criteria

The system:
- [ ] Byte-exact resize round trip (Feature 2.1 acceptance) — automated test
- [ ] Passes vttest sections 1, 2, 3, 8, 11 (cursor, screen, characters, modes, xterm) with zero regressions vs endless
- [ ] Zero locks on the state↔render path (audit: the only permitted lock is the suspendProcessing lifecycle gate)
- [ ] Reader thread: zero allocations after session start (instrumented assert)
- [ ] `ctrl+l` goes to the program: at a zsh prompt the shell clears the screen and redraws the prompt, and history stays; the shell's `clear` program erases history `[AMENDED 2026-11-10]`
- [ ] Ephemeral components and resizes never alter SSOT content (hash check)

An end-user can:
- [ ] Run vim, fzf, lazygit, tmux inside EVE without visual defects
- [ ] Navigate any directory tree entirely by keyboard and open a file with a configured tool
- [ ] Preview an image and a source file without leaving the keyboard
- [ ] Resize the window during `yes`-level output flood without losing a line the SSOT retired

## Architecture Constraints (binding, from `PLAN-Grand-Scheme.md` §8)

- ❌ The tick: `jam::Properties`, Document, mutex, allocation, block, yield, sleep. The
  wait between ticks belongs to the driver. ARCHITECT: *"audio thread STILL
  LOCK FREE, processBlock never blocked as PROCESSOR"*
- ❌ Widget-owned content; paint-path writes
- ❌ Wrapped grid as truth; baked colours in state; ANSI beyond the two edges
- ❌ Terminal mental model from training data — `PLAN-Grand-Scheme.md` §0/§1 govern
- ❌ State as a host parameter: `bypass` is the one host parameter. ARCHITECT: *"we dont need to expose any `parameter` that should be just internal host-client contract"*
- ❌ `setValueNotifyingHost` or any lock on the clock. ARCHITECT: *"using
  setValueNotifyingHost is smell"*
- ❌ A second copy of a truth: a counter beside a row's atom count, a member
  that mirrors a Model value, a second dirty flag
- ❌ A second prepare path beside the clock's start. The clock starts through
  `prepare()` only: from the host's `prepareToPlay`, from a `winsize` change,
  from a state restore, and from `clearHistory`, which runs its body through the same setup change.
  `releaseResources` stops it and closes the device. ARCHITECT: *"winsize changed,
  prepare whatever"*; *"must be UNIDIRECTIONAL, one flow, one path"*
- ❌ A second thread context between PTY readiness and the clock
- ❌ A manual call of `getStateInformation` or `setStateInformation` to read or write one
  value (a row, a size, a focus), or to carry rows between a host and EVE. A host saves
  and restores the whole state; `jam::AudioProcessor` guarantees that contract. ARCHITECTURAL CONTRACT.
  ARCHITECT: *"POKING getState/setState MANUALLY IS NOT ALLOWED. it's ARCHITECTURAL
  CONTRACT GUARANGEED by juce."*
- ✅ Single-surface: one PTY, one buffer, one widget per instance; END muxes
- ✅ Two lanes, one tree: AudioModel for automatable parameters, jam::Model for
  the terminal state machine, its tree inside the `jam::AudioModel` state
- ✅ `EVETerminalProcessor` owns its clock in every host; above the seam,
  the contract of `jam::AudioProcessor`. ARCHITECT: *"we only take over the control at seam we need
  to drive ourselves"*

---

*Exact key strings, message strings, and default values above are shipped defaults
proposed by CONDUCTOR — ARCHITECT's correction pass amends them in place.*

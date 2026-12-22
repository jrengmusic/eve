# EVE — JAM Audio Plugin Project

---

## Project Identity

| Field | Value |
|-------|-------|
| **Name** | EVE |
| **Type** | JAM Audio Plugin — Effect (Fx) |
| **Version** | 0.0.1 (`project-info.md`, `## index`, `@versionString`) |
| **Stack** | C++17, JAM framework, Vulkan renderer. No JUCE |
| **Formats** | Standalone, VST, VST3, AU (`project-info.md`, `## plugin format`) |
| **Platforms** | macOS 11.0+ (x86_64 + arm64), Windows 11 22H2+ (MSVC, clang-cl) |
| **Root** | `/Users/jreng/Documents/Poems/dev/eve` |

---

## Current State

**Last Sprint:** see the top entry of `carol/SPRINT-LOG.md`. Plans and status: `PLAN-finder-0-tracker.md` (index, canon rulings, carried checks), `PLAN-finder-2-preview.md`, `PLAN-finder-3-anywhere.md`, `PLAN-finder-model.md`, `PLAN-index-lane.md`, `PLAN-Grand-Scheme.md`, `PLAN-terminal-prefix-keys.md` (runtime test open) and `PLAN-eve-juce-free.md` (Step 46 open).

**Active ODE:** None.

**Active Debt:** `DEBT-20261105T000000` (Windows runtime test).

**Architecture rulings:** `SPEC.md` (Core Principles 7–10, State Model, Architecture Constraints) and `PLAN-Grand-Scheme.md` (amendments 2026-10-27 in §0, §3.9, §8). Read them before any change to state, parameters, threads or the clock.

---

## Layer Order & Key Source Dirs

1. **JAM modules.** The rows of `project-info.md`, `## modules`, in link order, with the dependencies of each module. The `module` block of `../jam/cast/jam.cast` adds each one as an `INTERFACE` library. Source: `../jam/`.
2. **EVE application.** One static library holds the shared code. The `plugin` block of `../jam/cast/jam.cast` makes one target per format from it, with the sources of `jam_plugin_client`.

| Path | Role |
|------|------|
| `Source/EVEProcessor.h/.cpp` | Plugin entry, state serialisation (one `jam::AudioModel` tree with the terminal Model child), MASTER BYPASS parameter, `prepareToPlay` / `releaseResources` told to the terminal chain, `processBlock` audio only, `prepare()` → `prepareToPlay` |
| `Source/EVETerminalProcessor.h/.cpp` | Terminal chain on its own clock (`jam::VirtualDevice`, the chain is its `jam::AudioIODeviceCallback`): TTY (`$SHELL`), input lane, decoder (`jam::TerminalProcessor`), row ring (`jam::TerminalBuffer`), record (`jam::Swap`), and the terminal state machine (`jam::Model`, the Model lane) |
| `Source/EVEStandaloneApp.h/.cpp` | Standalone application (`jam::ApplicationBase`): the window of the editor and the plugin state file |
| `Source/ShellIntegration.h/.cpp`, `Source/shell/` | Shell integration: the hook scripts, the shell arguments and the environment of the shell |
| `Source/TerminalMemoryTTY.h/.cpp` | Record and replay of a TTY, for the profile builds |
| `cygwinPTY/` | Pty helper for MSYS2 and Cygwin shells on Windows, with its own `project-info.md`. Its archive goes to `Source/windows/` |
| `Source/EVEView.h/.cpp` | Plugin editor: theme, component registry and view construction. `registerButtons` registers the buttons, `registerViewComponents` registers the TextEditor with its event binding (`bindToEvents`), `addFinder` builds the `jam::FinderComponent` in a `jam::PopupMenu` at the prompt row, `registerCallbacks` registers the UI scale, open file, markdown, dismiss, zoom in, zoom out, zoom reset, message, history capacity, open, list down, list up and finder callbacks, and `registerTerminalEvents` dispatches the Model row changes. `documentLoader` (`jam::DocumentLoader`) reads and parses a markdown file off the message thread, and `addMarkdown` shows it. EVEView owns the ephemeral components and their styles (`ephemerals`, `ephemeralStyles`) |
| `../jam/jam_finder/finder/` | Finder (JAM module): `FinderComponent`, a `jam::MatrixComponent` of `SearchPane`, `ListPane` (`DirectoryListComponent`) and `PreviewPane`; `FinderIndex`, the directory index and its jobs. One walk of the directory feeds the fuzzy search and the Finder browse |
| `Source/generated/` | CAST output: `ProjectInfo.h`, `Identifiers.*`, `Files.*`, `Generated.h`, `PluginMetadata.cpp` (do not edit) |
| `Source/layout/` | Layout and style documents: `default-eve.md`, `component.md`, `parameters.md` (`## parameter`: the automatable host parameters; `## model`: the rows of the terminal state machine), `style.css`, `SettingsLayout.html`. `default-eve.md` gives `display.md`. The one `style.css` gives `theme.md`, with these blocks: `:root` (`:1-60`, the palette), `.appearance` (`:61`) and `.appearance.DARK` (`:556`, the colour ids and font ids), `.metrics` (`:906`), `@font-face` rules (`:1515`, give `## fonts`), and `.markdown` (`:2123`) and `.markdown.DARK` (`:2128`, the overrides of the markdown TextEditor) |
| `Source/buttons/`, `Source/icons/`, `Source/fonts/` | Button SVGs, app icon, bundled faces (`project-info.md`, `## layout glob`, row `symbols`) |

---

## Key Docs

| Document | Role | Status |
|----------|------|--------|
| `SPEC.md` | Normative specification (0.0.1) | Present |
| `PLAN-Grand-Scheme.md` | Architecture, evidence, non-negotiables | Present |
| `ARCHITECTURE.md` | System architecture | Not present |
| `project-info.md` | SSOT for build metadata | Present |
| `carol/SPRINT-LOG.md` | Cross-session work log | Present |
| `DEBT.md` | Inter-sprint debt ledger | Present |

---

## Doxygen

| Library | Index | Status |
|---------|-------|--------|
| EVE (project) | `docs/xml/index.xml` | Present. Regenerate: `ninja -C Builds/Debug doxygen`. The target also regenerates the index of JAM |
| JAM | `~/Documents/Poems/dev/jam/docs/xml/index.xml` | Present |

KANJUT and CIUM are not used by EVE. Their indexes are not listed. `~/Documents/Poems/JUCE/docs/xml/index.xml` is a reference only: no EVE source uses JUCE.

Read the index first, then the compound XML, before any grep. See the `doxygen-protocol` skill.

---

## Build

1. `project-info.md` is the SSOT. `CMakeLists.txt` is generated from it by CAST. Do not edit `CMakeLists.txt` by hand.
2. Regenerate and build: `cast cast/spell.md --debug`.
3. Build directories: `Builds/Debug`, `Builds/Release`.
4. The JAM build blocks (modules, plugin formats, bundles, shaders, binary data) are fences of `../jam/cast/jam.cast`. `cast/spell.md` binds them into `cast/cmake.cast`.
5. Compiler and linker flags: `project-info.md`, `## compile option` and `## link option`. A Release build uses link time optimisation when the compiler supports it.
6. Property lists: `## au components`, `## property list` and `## standalone property list` give `AU-Info.plist`, `Plugin-Info.plist` and `Standalone-Info.plist`.
7. Shaders: glslc compiles `*.vert`, `*.frag`, `*.comp` of `../jam/resources/shaders` to `*.spv`, with dependency tracking.
8. Release signing: each format in the `signFormats` row of `cast/signing.md` is signed with `codesign`, and AAX with `wraptool`.
9. Ignore LSP errors that come from a module file outside its unity build. The compiler is the truth.

---

**Rock 'n Roll!**
**JRENG!**

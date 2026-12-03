# EVE — JUCE Audio Plugin Project

---

## Project Identity

| Field | Value |
|-------|-------|
| **Name** | EVE |
| **Type** | JUCE Audio Plugin — Effect (Fx) |
| **Version** | 0.0.1 (`CMakeLists.txt:62`) |
| **Stack** | C++17, JUCE 8.0.17, JAM framework, Vulkan renderer |
| **Formats** | Standalone, VST, VST3, AU (`CMakeLists.txt:75`) |
| **Platforms** | macOS 11.0+ (x86_64 + arm64), Windows (MSVC) |
| **Root** | `/Users/jreng/Documents/Poems/dev/eve` |

---

## Current State

**Last Sprint:** see the top entry of `carol/SPRINT-LOG.md`. Plans and status: `PLAN-finder-0-tracker.md` (index, canon rulings, carried checks), `PLAN-finder-2-preview.md`, `PLAN-finder-3-anywhere.md`, `PLAN-finder-model.md`, `PLAN-index-lane.md` and `PLAN-Grand-Scheme.md`.

**Active ODE:** None.

**Active Debt:** `DEBT-20261105T000000` (Windows runtime test).

**Architecture rulings:** `SPEC.md` (Core Principles 7–10, State Model, Architecture Constraints) and `PLAN-Grand-Scheme.md` (amendments 2026-10-27 in §0, §3.9, §8). Read them before any change to state, parameters, threads or the clock.

---

## Layer Order & Key Source Dirs

1. **JUCE 8.0.17 + patches.** Twenty patches, applied in order at configure time to a cached copy (`CMakeLists.txt:143-164`). Source: `../../JUCE`.
2. **JAM modules.** Twenty-three modules added with `juce_add_module` (`CMakeLists.txt`, MODULES section, from the `@user-module` rows of `project-info.md`): core, audio_devices, debug, data_structures, dsp, gui, graphics, animation, freetype, vulkan, style, markdown, document, web, plugin_bootstrap, pdf, mermaid_diagram, markdown_graphics, terminal, fuzzy, profiler, subprocess, finder. Source: `../jam/`.
3. **EVE application.**

| Path | Role |
|------|------|
| `Source/EVEProcessor.h/.cpp` | Plugin entry, state serialisation (one APVTS tree with the terminal Model child), MASTER BYPASS parameter, `prepareToPlay` / `releaseResources` told to the terminal chain, `processBlock` audio only, `prepare()` → `prepareToPlay` |
| `Source/EVETerminalProcessor.h/.cpp` | Terminal chain on its own clock (`jam::VirtualDevice`, the chain is its `juce::AudioIODeviceCallback`): TTY (`$SHELL`), input lane, decoder (`jam::TerminalProcessor`), row ring (`jam::TerminalBuffer`), record (`jam::TerminalSwap`), and the terminal state machine (`jam::Model`, the Model lane) |
| `Source/EVEView.h/.cpp` | Plugin editor: theme, component registry and view construction. `registerButtons` registers the buttons, `registerViewComponents` registers the TextEditor with its event binding (`bindToEvents`), `addFinder` builds the `jam::FinderComponent` in a `juce::PopupMenu` at the prompt row, `registerCallbacks` registers the UI scale, open file, markdown, dismiss, zoom in, zoom out, zoom reset, message, history capacity, open, list down, list up and finder callbacks, and `registerTerminalEvents` dispatches the Model row changes. EVEView owns the ephemeral components and their styles (`ephemerals`, `ephemeralStyles`) |
| `../jam/jam_finder/finder/` | Finder (JAM module): `FinderComponent`, a `jam::MatrixComponent` of `SearchPane`, `ListPane` (`DirectoryListComponent`) and `PreviewPane`; `FinderIndex`, the directory index and its jobs. One walk of the directory feeds the fuzzy search and the Finder browse |
| `Source/generated/` | CAST output: `Identifiers.*`, `Files.*` (build-time, do not edit) |
| `Source/layout/` | Layout and style documents: `default-eve.md`, `component.md`, `parameters.md` (`## parameter`: the automatable host parameters; `## model`: the rows of the terminal state machine), `style.css`, `SettingsLayout.html`. `default-eve.md` gives `display.md`. The one `style.css` gives `theme.md`, with these blocks: `:root` (`:1-59`, the palette), `.appearance` (`:60`) and `.appearance.DARK` (`:538`, the colour ids and font ids), `.metrics` (`:888`), `@font-face` rules (`:1367`, give `## fonts`), and `.markdown` (`:2107`) and `.markdown.DARK` (`:2112`, the overrides of the markdown TextEditor) |
| `Source/buttons/`, `Source/icons/` | Button SVGs, app icon |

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
| EVE (project) | `docs/xml/index.xml` | Present. Regenerate: `ninja doxygen` |
| JAM | `~/Documents/Poems/dev/jam/docs/xml/index.xml` | Present. Regenerate: `<leader>bd` in nvim |
| JUCE | `~/Documents/Poems/JUCE/docs/xml/index.xml` | Present |

KANJUT and CIUM are not used by EVE. Their indexes are not listed.

Read the index first, then the compound XML, before any grep. See the `doxygen-protocol` skill.

---

## Build

1. `project-info.md` is the SSOT. `CMakeLists.txt` is generated from it by CAST. Do not edit `CMakeLists.txt` by hand.
2. Regenerate and build: `cast cast/spell.md --debug`.
3. Build directories: `Builds/Debug`, `Builds/Release`.
4. JUCE version gate: exact match to 8.0.17 (`CMakeLists.txt:139`, `:244-247`). A mismatch stops configure.
5. Patched JUCE cache: `~/.cache/cast/juce/<hash>` on macOS, `%LOCALAPPDATA%/cast/juce/<hash>` on Windows (`CMakeLists.txt:166-170`). The hash covers the JUCE version and the patch files.
6. Compiler flags:
   - macOS Release: `-O3 -flto=thin -Wno-{shadow,unused-parameter,float-equal,sign-conversion,switch-enum,implicit-float-conversion} -dead_strip`
   - Windows Release: `/O2 /GL /permissive- /Zc:rvalueCast /W4 /FC /wd{...}`, linker `/LTCG /OPT:{REF,ICF}`
   - Debug: `-O0 -g` (macOS) or `/Od /Zi` (Windows)
7. Shaders: glslc compiles `*.vert`, `*.frag`, `*.comp` to `*.spv`, with dependency tracking (`CMakeLists.txt:493-527`).
8. Release signing: each format in `CAST_SIGNING_signFormats` is signed with `codesign`, and AAX with `wraptool` (`CMakeLists.txt:735-750`).
9. LSP errors come from the JUCE module system. Ignore them. The compiler is the truth.

---

**Rock 'n Roll!**
**JRENG!**

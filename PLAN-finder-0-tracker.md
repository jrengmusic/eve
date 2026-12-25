# PLAN: Finder — Tracker and Canon

**RFC:** none — objective from ARCHITECT prompt
**Date:** 2026-11-07, amended 2026-12-01
**BLESSED Compliance:** verified
**Language Constraints:** C++17 / JUCE 8.0.14 / JAM (LANGUAGE.md, C++ / JUCE)

## Overview

This file is the index, the status tracker and the canon of the Finder work. Each part is one plan.
ARCHITECT supervises each part and locks each part alone. ARCHITECT: *"current understanding is the CANON moving forward"*.
ARCHITECT can shift a design at any part: *"plausible at execution on each plan, ARCHITECT might shift design and rulings when we found most effective and efficient pattern. but still the principle stands."*

[AMENDED 2026-12-01] ARCHITECT: *"update the whole grand-scheme, and multi part plan. hygiene, delete supersed/completed. my rules here supersed all. finder design exactly like we discuss now."* The FuzzyFinder rulings 50 to 66 replace the Finder rulings 30 to 49. Parts 6 to 10 rested on rulings 31 to 49, thus their files are deleted.

## Status

| Part | Plan | Status | Depends on |
|---|---|---|---|
| 1 | Markdown opens as an ephemeral component | Done 2026-11-08. `EVEView::addMarkdown` (`EVEView.cpp:790-834`), the `markdownFile` row (`:340-359`). File deleted 2026-12-01. | |
| 2 | `PLAN-finder-2-preview.md` | Written. Not locked. | 1 |
| FuzzyFinder | `PLAN-fuzzy-finder.md` | Code done, then replaced by `PLAN-finder-3-anywhere.md`. Rulings 71 to 78 moved here. File deleted 2026-12-03. | 2 |

Parts 3, 4 and 5 were deleted 2026-11-08. Parts 6 to 10 were deleted 2026-12-01.

Plans outside the numbered parts, tracked here:

| Plan | Status |
|---|---|
| `PLAN-text-editor-absorption.md` | Locked 2026-11-07. Steps 11 and 13 superseded by `PLAN-style-isomorphism.md` (`:3`). Steps 14 to 16 discarded: ARCHITECT *"discard all alternate scrollbar. remove all instrumentation."* The file is not in the eve root. |
| `PLAN-style-isomorphism.md` | Locked. Step 10 is closed: `ENDLookAndFeel` is deleted. Step 11's width is END's `## scrollbar` `thickness` row (`end/Source/config/theme/gfx/theme.md:108-120`). The file is not in the eve root. |
| `PLAN-Grand-Scheme.md` | Founding RFC and architecture rulings. Not a step plan. |
| `PLAN-finder-3-anywhere.md` | Code done. Its acceptance checks moved to **Carried checks**. File deleted 2026-12-25. |
| `PLAN-finder-model.md` | Done 2026-12-25. The last items of Step 11 are the conversion assert (`jam_RangedDirectoryIterator_windows.cpp`) and `setScheme`, which parses the pattern again (`jam_FuzzyFinder.cpp`). Its runtime check moved to **Carried checks**. File deleted 2026-12-25. |
| `PLAN-index-lane.md` | Done. File deleted 2026-12-25. |
| `PLAN-peer-keyboard-focus.md` | Code done 2026-12-25. The runtime test on macOS is open (`## Verification`, item 2). The runtime test on Windows is `DEBT-20261105T000000`. |
| `PLAN-preview-layout.md` | Done. `PLAN-instant-preview.md` replaced Step 1. File deleted 2026-12-03. |
| `PLAN-instant-preview.md` | Done 2026-12-03, with the runtime fixes R1 to R3. File deleted at the sprint log. |

## The contract of every part

ARCHITECT, verbatim:

- *"no hardcoding to anything, and more importantly FULLY EVENT driven BLESSED compliant. everything is STATE model, listener react with direct lookup registered callback, always unidirectional, always SSOT. no manual state management, no manual boolean flags, no hacking with handroll anything. so designing the state management faithful synergy with Model and CommandManager is NON-NEGOTIABLE"*
- *"this codebase has building blocks, has the established pattern. no new semantics, no new pattern, must be design by contract."*
- *"DO NOT FILL IN THE GAPS WITH ASSUMPTIONS, NEVER FROM YOUR INFERENCE."*
- *"use Model as parameter, event driven registrable callback, with command manager, no handrolling anything"*

## Canon: rulings, verbatim

In rulings 17, 19, 20, 23, 24 and 27, `MarkdownComponent` names the read-only `jam::TextEditor`. ARCHITECT: *"MarkdownComponent could be deleted"*; *"TextEditor now serves as the SSOT of Text rendering widget. setReadOnly (true), becomes preview widget."* Rulings 4, 5, 6, 10 and 13 were superseded by the OPEN rulings that `SPEC.md` quotes (**OPEN mode**), and are deleted. ARCHITECT: *"the design is wrong. we dont need LIST mode at all. it's always only OPEN mode."*

### The list contract

1. *"Left/Right Panel is NOT for ls/eza whatever CLI run as file list"*
2. *"ls can be clicked, but this should not be exclusive to list above active prompt."*
3. *"we should track as TextEditor state, whether there are "column list" exists on history"*
7. *"left/side panel as previously planned as ls side panel idea discarded."*
8. A column list is *"Any block with real files"*.
9. *"LIST and OPEN mode must start from TERMINAL mode."* LIST mode is superseded: OPEN is the only link mode (`SPEC.md`, **OPEN mode**).

### TextEditor modes

11. *"its NORMAL, VISUAL (block, line, etc), TERMINAL are the canon"*
12. *"but we can register arbitrary MODE, with callback."*
14. *"the usage of Status bar as modal exactly the same. but EVE as owner could wire extra MODE and register the callback"*
15. Under END: *"EVE gives rows to END"*.

### Ownership

16. *"reminder juce::Component hierarchy is not the same with ownership. completly different."*
17. *"EVEView could have pointer of FinderComponent, PreviewComponent, MarkdownComponent, (future PdfComponent) for example"*
18. *"those component always ephemeral driven by EVE's Model state. can be created anywhere, anytime"*
19. *"MarkdownComponent serves the same contract, if it's being called by open with, reset, addAndMakeVisible, toFront of TextEditor, so terminal actually still active in its backround, until user close the component with cmd+w (same shortcut with closing panel) BUT this must always WIN when there's Markdown file opened"*
20. *"cmd+w should be MarkdownComponent (full panel) `exit`."*
21. *"current markdown preview is garbage, clicking md file create component with wrong layout etc etc nothing need to be kept"*

21a. *"cmd+w should close whelmed first."*; *"EVE could have parameter if whelmed is opened, END always know its chilren state"*

### Preview

22. *"what actually current PreviewComponent is ImagePreviewComponent"*
23. *"PreviewComponent content then could be contextual: FilePreviewComponent, MarkdownComponent, ImagePreviewComponent, PdfComponent etc"*
24. *"yes. our native ImagePreview still showing metadata"*; *"probably the metadata rows could use MarkdownComponent with frontmatter? we dont need to reinvent nor handrolling anything"*
25. *"no. only metadata. no tags."*
26. *"only PreviewComponent with ImagePreviewComponent content scale to fit, otherwise scroll"*
27. *"MarkdownComponent is dumb. does not care the context and rendering context."*
28. *"a gui Style for actual Markdown preview, this is how whelmed rendered"*
29. *"a `terminal` mono style because we seamless UI to terminal cell mono, for ImagePreview metadata"*; *"but [2] is not hard constraints, because for metadata block especially we could still just use full GUI style markdown but with Display (not mono) fonts/colour scheme"*

29a. *"frontmatter should be free to add/config, what type of metadata we want to use/show, from as itself a metadata, it's all just data key/value properties, including its icon"*
29b. *"colourId better, the data is free. closed table mean the slots fixed but still configurable for any svg / codepoints just like colour and font"*

### FuzzyFinder [2026-12-01]

50. *"ctrl+f to open modal component at active prompt"*
51. *"search bar to type like fzf, from cwd recursively to deepest hierarchy"*
52. *"when nothing typed, empty search bar, 2 pane split act like mini finder. left side parent hiearchy file tree, right side cwd this is equivalent UI/UX like finder/explorer"*
53. *"default ctrl+f open finder, hjkl no navigate, i (insert mode) focus to search bar to type, result showing like fzf"*
54. *"at finder mode, only when left side is cwd or deeper hiearchy, right side becomes preview component (also like finder preview colum)"*
55. *"FileTree and SearchBar already exists on jam now, used by tit History. but we're using it now at gui as widget. siblings to TextEditor at EVEView"*
56. *"Pane is Viewport, menu like, dropdown (combo box?) direction could be up or down, according to active prompt position. default down."*
57. *"Dropdown content size to show could be set by user config, wither number (rows) to cap, or auto"*
58. *"auto means, when space available show maximum deepest num files currently browse at"*
59. *"at finder mode (file tree), shift+enter at directory is cd to that directory, at file open file (known type registered, SSOT lane with open file by clicking ls, or OPEN mode)"*
60. *"at fuzzy finder mode (inset, search bar not empty), left pane file list filtered, right side Preview Component exactly like fzf"*
61. *"probably something we could learn from ~/Documents/Poems/dev/fzf/"*; *"reminder reference only to learn isomorphic, logic business, never byte-to-byte translate. our architecture must adhere to /contract and codebase established pattern verbatim"*
62. *"must use framework API to its fullest extent"*
63. *"`enter` return key itself ideally can, keyboard binding should not be hardcoded to global, but contextual, which ever component get keyboard focus, win the map, win the key"*
64. *"one global map, define and expose to user to override: correct. but that does not mean, each action must be unique key. we have so many layer, with modal mode, and with component focus, exactly same pattern, nothing new, the exact same keyboard key, combo, can always be used since the design must be contextual. finder is always ephemeral, always at front, always want focus, always want keyboard, it's always win, there is no excuse whatever key we want to use occupied"*
65. *"we have FileTreeComponent"*; *"we have SearchBar"*; *"2 mode, typing search bar like fzf, and browsing file tree like Finder"*
66. *"search bar IS fzf. eve finder IS fzf. only different on representation."*; *"why dont we fix the design and tit got it for free?"*; *"both could be exactly implemented on one SSOT design"*; *"std::map<juce::String, std::unique_ptr<Folder>> wrong container. you need map? use jam::HashMap"*
67. *"isnt this just ephemeral ComboBox?"*; *"we also have our own PopupMenu wrapper, since take over chrome with glass, already cross platform. used by Selector IIRC"*; selection *"jam::PopupMenu (Recommended)"*. It replaces the host of ruling 55.
68. *"this ours, what stopping us to set not to ignore keypress?"*
69. *"this is gui, but inline with eve terminal, so it must be using the SSOT Style, StyleTerminal? be careful with this is logical pixel, the exact same Style used by tit for monospaced cell"*
70. *"what did you not understand about our Finder is fzf parity feature?"*, with the fzf screenshot: the dropdown spans the full terminal width under the prompt row; the list fills the left half; the preview fills the right half.
71. *"FinderComponent is MatrixComponent with fixed 3 panes: 2 ROWS. Top row: 1 line TextEditor, full width (after padding top parent padding) Bottom row, 2 column: Left and right pane."*; *"Open finder default: Finder mode. focused on left pane"*; *"press `i` at Finder mode, change mode to Fuzzy, move focus to SearchBar, type, fuzzy filter the result, blank shows all (exactly like fzf)"*; *"esc (once) at Finder mode, exit Fuzzy mode, enter Finder mode again. hjkl navigate, hl to switch pane focus, enter at file open known type, enter at directory cd to that directory and close FinderCompoenent"*; *"FinderComponent left default pane, top most must also have ../ so we can always traverse above current cwd parent"*
72. *"correction, `enter` browse, open the path in Finder, `shift+enter` cd to selected"*; *"folder : cd"*, *"file : open file"*
73. *"open at home, empty?"*; *"search bar should be pinned on top, exactly like fzf"*; *"no pane outline? where should i now where am i at? look at TIT HistoryView, this is IDENTICAL"*; *"outline for focused pane, highlight selection follow focus, correct colourId, iconId"*; *"this is too wide, must be `inside` EVE bounds, with inner padding (STYLE DRIVEN from css)"*
74. *"you are not using jam::Model for MatrixComponent? FinderComponent is stateless? manual management state machine? not FULLY EVENT DRIVEN?"*; *"no change to jam::Model"*
75. *"you should not run audit before my runtime test"*
76. (2026-12-02, runtime test) *"GARBAGE - why only 2 lines? - why pane outline cut off? be careful not to break terminal rendering, this symptoms of gui rendering are garbage - pressing `i` hang indefinitely, after couple of min, focus goes to searchbox, but keep spinning, message thread blocked"*; *"always from LEFT to RIGHT. LEFT is PARENT, so maximum num file(s) on PARENT. RIGHT would show scrollbar automatically when the content file(s) exceeds"*. The left pane at open: ARCHITECT's selection *"cwd's contents"*. It replaces the ruling 72 selection *"The cwd's parent folder"*.
77. (design) *"why using box characters at all???? THIS IS GUI COMPONENT, NOT TUI"*; *"what is setEntries? wrong semantics the component could be on demand, create and destroy. cwd file tree could be created as Document in bg, in parallel, instaneously, complete AST, parse once, memoized, cache, complete at creation, zero copy, zero alloc, zero mutation, ZERO RULES APPLIED. we probably need to re-index one level parent up, once cwd changed, so it's always recursive to childern"*; *"what can we learn from ~/Documents/Poems/dev/fzf/ ? Why we cant be faster? we can parse simd, in parallel, memoized, we never copy, it does not make any sense"*; *"jam::Array<juce::String> ??? why not using jam::Strings"*; *"why 2 lookup table? Document is the SSOT, meaning FuzzyFinder model is wrong"*
78. (style) ARCHITECT's selection *"StyleTerminal, by sheet (Recommended)"*, then *"it should one lane StyleCustom::drawPaneOutline only, monospaced/cell vs pixel decided by style.css if both terminal (tit, cast) not using that path, then fix it"*
79. (2026-12-22) *"Finder has 2 mode. Fuzzy and Finder. Fuzzy is default parity UX as fzf. Finder we can browse."*; *"`esc` is Finder mode, `i` (insert) is fuzzy mode, type to filter. dismiss only at Finder mode, so manual dismissal is double esc as default."*; *"dont hardcode Fuzzy or Finder to FinderComponent. the content could be dynamically created from anywhere, any data, index is exact same contract. but the the list is not always file from cwd. for example, wired with eve terminal protocol, we could replace my nvim snacks picker with eve gui finder component (future work, which already designed)"*. It replaces the opening mode of ruling 71 and the abort rule of `PLAN-finder-3-anywhere.md`, Step 8.3.
80. (2026-12-22) *"i dont want cmd+w to be registered at all"*. The finder has no `cmd+w` row. The markdown panel keeps its row (ruling 20).

## Questions no read answers

All are closed. Each keeps its answer here.

1. **Part 2, image content.** Closed. ARCHITECT selected *"Painter plus markdown"*: `FilePreviewComponent` keeps its image box over a `MarkdownComponent` of the metadata.
2. **Part 2, metadata header.** Closed. ARCHITECT selected *"Caller gives it"*: `addProperties (properties, header)`, with `Properties` as the default.

## Language / Framework Constraints

LANGUAGE.md, C++ / JUCE: one object, one translation unit (`LANGUAGE.md:34-35`). Each new object is one header and one `.cpp`.

## Dependency & API Inventory

Each part lists its own. COUNSELOR regenerates the doxygen XML before it cites a location from the XML.

## Carried checks (ARCHITECT runs)

From `PLAN-1-preview-protocol.md`, Acceptance:

1. `imgcat a.png` at the prompt: the image sits in its cell box, and text below stays on the grid.
2. `chafa -f iterm a.png`, `chafa -f sixel a.png`, `kitten icat a.png`: the same box as kitty shows.
3. `fzf --preview 'eve preview {}'`: the image fills the box, the GIF loops in place, the terminal does not stall. A text file shows no image. `escape` removes the image.
4. Scroll, resize, zoom: the image stays on its cells. Text shows over it. An erase sequence ends it, and a new image in the same cells replaces it.
5. `eve preview a.png width=20`.
6. `kitten icat --unicode-placeholder a.png` survives a redraw.

From `PLAN-1-preview-protocol.md`, Risks: a box in a block split keeps only the part in its owner block (`jam_TerminalSwap.cpp:255-267`), and the fix waits for a report from a run. A second Kitty `a=p` placement of one id moves the box.

From `PLAN-host-client-state.md`, Verification:

1. `exit` in a focused pane, then in an unfocused pane: that pane closes. Last pane: the tab closes. Last tab: END quits.
2. `exit` in standalone EVE: the application quits with its state saved.
3. Tab name follows `title`, then `foregroundProcess`, then `cwd`. A split starts in the inherited `cwd`.
4. Zoom, mode and focus under END still work. Resize a pane: no shell restart, no lost history.
5. Load EVE as VST3, then as AU, and repeat 1 and 3.

Also from that plan: `Session.cpp:108` gates `PluginState` by company name (Step 8.5). ENAX is formalised later with CLAP (`end/SPEC.md:38`).

From `PLAN-terminal-bugs.md`, Verification:

1. Ctrl+G from a long Claude Code prompt, then quit nvim. Expect no overlaid rows. Scroll up. History is intact.
2. nvim: `i` gives a bar. Esc gives a block. Quit, and the shell has a steady block.
3. Drag one file, then several with spaces in their names, to the prompt. Expect quoted paths, joined by a space, with no Enter.
4. Open EVE under PaperWM many times after the zshrc edit. Expect no OMP error, and one prompt redraw after the tile settles.
5. Drag the window corner, and pause during the drag. Expect no winsize change until release.

From `PLAN-finder-3-anywhere.md`, Acceptance, and `PLAN-finder-model.md`, Verification:

1. `ctrl+f` at `~`: the finder opens at once. The list streams, and the selection moves without a stall. Images in the terminal keep decoding during a walk. `escape` closes the finder without a stall.
2. A second EVE start shows the index of a known folder at once.
3. Pane outlines and padding show. The list background is the pane background.
4. A Markdown file in the preview does not stop the typing in the search bar.
5. `eve finder` in EVE prints the selected path. `eve finder expect=ctrl+v` prints `ctrl+v` and the path when `ctrl+v` accepts. Escape exits with 130.
6. `eve finder source="git ls-files"` lists the command output in the fuzzy mode.
7. In tmux, `eve finder` reaches EVE through the passthrough. `vim $(eve finder)` opens the selection.
8. `tit` opens its window as before. `tit --help | cat` prints the help.

MACHINIST items from `PLAN-terminal-bugs.md`, for ARCHITECT to send to MACHINIST:

1. `~/.config/zsh/zshrc:181`: replace `TRAPWINCH() { omp_repaint_prompt }` with `_omp_arm_repaint() { TRAPWINCH() { omp_repaint_prompt }; add-zsh-hook -d precmd _omp_arm_repaint }` and `add-zsh-hook precmd _omp_arm_repaint`. The hook is added after `_omp_precmd`, so `_omp_status` has a value when the trap can fire.
2. `~/.config/nvim`: change the highlight or the query for `shortcut_link` (`markdown_inline/highlights.scm:81`) and `pipe_table_header` (`markdown/highlights.scm:30-31`), so a pandoc grid table does not show them.

Debt: `DEBT-20261105T000000` stays in `DEBT.md` (Windows runtime test).

## BLESSED Alignment

- **Bound:** EVEView owns each ephemeral component (rulings 16 to 19).
- **Lean:** one FuzzyFinder serves both modes. The modes differ only in what the panes receive (rulings 65, 66).
- **Explicit:** every decision line here quotes ARCHITECT.
- **SSOT:** this file is the one tracker. Each part cites it.
- **Stateless:** state is Model rows. Views react (the contract above).
- **Encapsulation:** JAM holds the widgets. EVEView shows `FinderComponent` in a `jam::PopupMenu` (ruling 67).
- **Deterministic:** the same rows give the same view.

## Risks / Open Questions

None open. Each part locks alone, on ARCHITECT's approval.

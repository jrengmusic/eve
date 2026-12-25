# EVE
**Embeddable Viewport Endpoint**

EVE is the fastest modern terminal emulator built with lock free audio architecture discipline. "Fastest" is profiled, measured, and compared head to head with the most popular modern terminal emulators available.

---

## Why

A terminal's content should never be destroyed — not by SIGWINCH, not by a window resize. EVE is a terminal whose content survives every resize, and whose surface composes with Finder-grade file navigation.

EVE is a JAM application, not a terminal. Every widget is a `jam::Component`. The terminal is one Component — the center core — among ours.

---

## Architecture

EVE is built as an audio plugin is built: Model, View, Processor. The Model holds the state. The Processor — the clock's tick, under audio discipline — owns terminal emulation. The View Components are dumb: they paint and own nothing.

The clock's tick reads and writes the PTY and decodes the bytes. The message thread lays out and paints. Lock-free FIFOs join them. The terminal chain starts no thread. The Finder index and the document loader use worker threads. The terminal chain owns its clock, and the TTY clocks it in the PTY's own rhythm.

Rendering never touches the terminal. Images from the terminal arrive as bytes, one way, to the message thread, and real `jam::Component` widgets draw them.

The specification is [SPEC.md](SPEC.md).

---

## What

### Speed

`seq 1 N` timed by the zsh `time` builtin inside each terminal, same machine. The full method and raw lines are in [comparison.md](comparison.md).

| terminal  | 1M      | 10M     | 100M     |
|-----------|---------|---------|----------|
| EVE       | 0.543 s | 5.474 s | 53.668 s |
| WezTerm   | 0.617 s | 6.299 s | 1:00.90  |
| Ghostty   | 0.642 s | 6.421 s | 1:02.08  |
| kitty     | 0.696 s | 6.915 s | 1:06.38  |
| Alacritty | 0.746 s | 7.422 s | 1:11.49  |

### Terminal

- Runs `$SHELL` (else `/bin/zsh`) on macOS and the MSYS2 zsh on Windows. On Windows, when that shell does not open, EVE tries PowerShell, then `cmd.exe`. The `shell` row of `## settings` sets a different shell. The shell integration supports zsh, bash and PowerShell: OSC 7 (working folder) and OSC 133 A, C, D (prompt and command marks). EVE also handles OSC 0 and 2 (title), OSC 8 (hyperlink; a click opens it through `openFile`), OSC 11 (background colour query), OSC 52 (clipboard write), DEC 2026 (synchronized output), XTVERSION and DECRQM. `SPEC.md` has the table.
- History lines are kept in a record on disk; the `history capacity` row of `## settings` sets how many (10000 by default).
- Reflow belongs to the view: wrapping follows the view's own width, never the PTY window size.
- Normal and visual modes with vim keys over the terminal content. The text editor carries its default keys, and a config row overrides a key by its command name.

### Shell API

The shell integration adds an `eve` command to `PATH`, so a script or a child process can run it. It speaks EVE's envelope, `ESC ] 1337 ; EVE ; <operation> ; <args> BEL`:

- `eve command <name>` — runs an EVE command, the same command a key binding runs.
- `eve preview <file> [argument]` — shows the image file at the cursor. No image bytes cross the terminal. The argument is one iTerm2 argument string, such as `width=20` or `width=20;height=10`. In an fzf preview command, `eve preview {}` fills the preview box. `eve preview` with no file shows nothing.
- `eve finder [args]` — opens the FuzzyFinder popup over the filesystem or a piped list, and replies with the selected path(s).

### Formats and platforms

Standalone, VST, VST3 and AU, on macOS (Intel and Apple silicon) and Windows. END hosts EVE in every pane.

---

## How

**Requirements:** a C++17 compiler (Xcode clang on macOS, MSVC on Windows), CMake 4.2 or newer, Ninja, ccache, Doxygen, CAST, the Vulkan SDK in `../../Vulkan`, and the JAM framework beside this repository (`../jam`).

```bash
cast cast/spell.md --debug
```

`project-info.md` is the source of the build metadata; `CMakeLists.txt` is generated from it.

On first launch, EVE writes its app config to `~/.config/end/eve/display.md`: display settings, key bindings, settings, and window chrome. In each host, END included, EVE reads its theme from `~/.config/end/eve/theme.md`, and writes the default there when that file is missing or older. The theme is the tree of the one `Source/layout/style.css`: the `:root` palette of named colours, the `.appearance` colour ids and font ids (with the 16 ANSI colours plus index 16, which is blank for a transparent background), the `.metrics` rows, the fonts from the `@font-face` rules, and the `.markdown` overrides. A `.DARK` block gives the dark values of its base block. Every key is plain lower-case words. The binary carries the defaults; a valid copy on disk overlays them row by row. A file with an error keeps the defaults and shows the error in EVE's overlay.

| Feature | Status |
|---------|--------|
| Image preview in the text (images, GIF animation) | In progress |
| Terminal images taken over from iTerm2, Sixel and Kitty, shown by Preview | In progress |
| Column lists from `ls`, in OPEN mode; `ctrl+shift+j` and `ctrl+shift+k` move the column list | Done |
| FuzzyFinder at the prompt: fzf search and Finder browse | In progress |
| Markdown files open as a full view, rendered as Whelmed renders them | Done |

---

## License

MIT.

---

*conceived with [CAROL](https://github.com/jrengmusic/carol)*

Rock 'n Roll!

**JRENG!**

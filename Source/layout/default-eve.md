---
version: 0.0.1
---

# EVE

This file is the virgin configuration of EVE. It carries only the app tables: the display settings,
the key bindings and the user configuration. It is the binary default of ~/.config/end/eve/display.md,
and it is written there when that file is missing or older. A valid disk copy overlays it row by row.
Keys are lower-case words that the reader formats to the reserved identifiers.

## display

Editor scaling, initial window size and zoom step.

+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| key                   | type    | value            | choices        | description                                                                            |
+=======================+=========+==================+================+========================================================================================+
| ligatures             | bool    | true             |                | Draw the ligature glyphs of the mono font.                                             |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| scroll duration       | numbers | 100, 200         |                | Wheel scroll animation duration range {short, long}, in milliseconds.                  |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| scroll duration range | numbers | 120, 480         |                | Scroll distance at which the duration is long and short, in pixels.                    |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| scroll easing         | numbers | 0.42, 0, 0.58, 1 |                | Cubic Bézier control points of the wheel scroll easing.                                |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| scroll step           | float   | 40               |                | Scroll distance per wheel notch, in pixels.                                            |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| size                  | numbers | 800, 600         |                | Initial window size in pixels {width, height}.                                         |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| zoom step             | float   | 0.1              |                | Zoom step of the zoom in and zoom out keys.                                            |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+
| finder rows           | string  | AUTO             |                | Rows of the finder list. A number caps the rows. AUTO shows the entries of the folder, |
|                       |         |                  |                | up to the free space.                                                                  |
+-----------------------+---------+------------------+----------------+----------------------------------------------------------------------------------------+

## keys

Key bindings. Format: "modifier+key", for example "cmd+=". Modifiers: cmd, ctrl, alt, shift. A row
here replaces the default row of its command name in the same mode and layer. An empty mode applies
in every mode. A value of one or two characters is matched by text character and is case-sensitive;
a two-character value is a sequence (gg). A key description such as ctrl+u or escape names a
non-printing key. The prefix key (\`) enters the prefix layer. A row with the layer prefix works
after the prefix key. Press \` twice to send it to the shell. sequence timeout (ms) ends a sequence
or a layer. Under END, END owns the prefix layer. In terminal mode paste (cmd+v, or ctrl+shift+v on
Windows) and newline (shift+return) also stay in EVE. Every other key goes to the shell.

+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| key              | type   | value                   | mode               | layer  | description                       |
+==================+========+=========================+====================+========+===================================+
| dismiss          | string | cmd+w                   | panel              |        | Close the panel.                  |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| finder           | string | ctrl+f                  | terminal           |        | Open the finder at the prompt.    |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| tree down        | string | j "cursor down"         | finder             |        | Move down in the focused pane.    |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| tree up          | string | k "cursor up"           | finder             |        | Move up in the focused pane.      |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| pane left        | string | h "cursor left"         | finder             |        | Focus the left pane.              |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| pane right       | string | l "cursor right"        | finder             |        | Focus the right pane.             |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| search           | string | i                       | finder             |        | Type in the search bar.           |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| browse           | string | return                  | finder             |        | Go into the folder, or up from    |
|                  |        |                         |                    |        | `../`; open a file.               |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| open file        | string | shift+return            | finder             |        | cd to the folder, or open the     |
|                  |        |                         |                    |        | file.                             |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| cancel           | string | escape                  | finder fuzzy       |        | Leave the search bar; in the      |
|                  |        |                         |                    |        | list, close the finder.           |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| toggle           | string | tab                     | finder fuzzy       |        | Mark the row, then move down.     |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| fuzzy down       | string | ctrl+j "cursor down"    | fuzzy              |        | Move down in the list.            |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| fuzzy up         | string | ctrl+k "cursor up"      | fuzzy              |        | Move up in the list.              |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| fuzzy open       | string | return                  | fuzzy              |        | Accept the row.                   |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| previous history | string | ctrl+p                  | fuzzy              |        | Show the previous query.          |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| next history     | string | ctrl+n                  | fuzzy              |        | Show the next query.              |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| zoom in          | string | cmd+=                   |                    |        | Zoom the editor in.               |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| zoom out         | string | cmd+-                   |                    |        | Zoom the editor out.              |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| zoom reset       | string | cmd+0                   |                    |        | Reset the editor zoom.            |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| settings         | string | cmd+,                   |                    |        | Open the settings.                |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| prefix           | string | \`                      | terminal           |        | Enter the prefix layer. Press it  |
|                  |        |                         |                    |        | twice to send it to the shell.    |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| normal           | string | escape                  | terminal           | prefix | Enter normal mode.                |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| visual character | string | v                       | terminal           | prefix | Enter visual mode.                |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| visual line      | string | V                       | terminal           | prefix | Enter visual line mode.           |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| visual block     | string | ctrl+v                  | terminal           | prefix | Enter visual block mode.          |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| open             | string | o                       | terminal           | prefix | Enter open mode.                  |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| list down        | string | ctrl+shift+j            | open               |        | Go to the newer column list.      |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| list up          | string | ctrl+shift+k            | open               |        | Go to the older column list.      |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| default mode     | string | escape                  | open               |        | Leave open mode.                  |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+
| sequence timeout | int    | 1000                    |                    |        | Time in ms to wait for the next   |
|                  |        |                         |                    |        | key of a sequence or a layer.     |
+------------------+--------+-------------------------+--------------------+--------+-----------------------------------+

## open with

What opens a file, by extension. The directory row gives the value of a directory. A row with no
extension in its key matches a file name, such as makefile. A value that names a command runs that
command. Any other value is a shell command, with the file as its last argument. An empty value
opens the file with the system default application, and so does any shell command while a program
runs in the terminal. Add any row.

+---------------+--------+----------+---------------------------------------+
| key           | type   | value    | description                           |
+===============+========+==========+=======================================+
| .c            | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .cpp          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .h            | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .hpp          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .cc           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .hh           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .rs           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .go           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .py           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .js           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .ts           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .jsx          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .tsx          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .java         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .kt           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .swift        | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .rb           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .lua          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .sh           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .bash         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .zsh          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .fish         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .pl           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .zig          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .asm          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .s            | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .cs           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .fs           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .ex           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .exs          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .clj          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .scala        | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .r            | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .m            | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .mm           | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .md           | string | markdown | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .txt          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .json         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .yaml         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .yml          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .toml         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .xml          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .html         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .css          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .csv          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .sql          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .graphql      | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .proto        | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .cmake        | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .gitignore    | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .editorconfig | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .env          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .ini          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .cfg          | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| .conf         | string | nvim     | Opens a file with this extension.     |
+---------------+--------+----------+---------------------------------------+
| makefile      | string | nvim     | Opens a file with this name.          |
+---------------+--------+----------+---------------------------------------+
| dockerfile    | string | nvim     | Opens a file with this name.          |
+---------------+--------+----------+---------------------------------------+
| directory     | string | cd       | Opens a directory.                    |
+---------------+--------+----------+---------------------------------------+
| any           | string |          | Opens a file that no other row names. |
+---------------+--------+----------+---------------------------------------+

## settings

Plugin settings. The chain populates the persisted-parameter subtree from this table on first
launch; the host state overrides it after restore.

+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| key               | type   | value                          | description                                                                    |
+===================+========+================================+================================================================================+
| ui scale          | string | MEDIUM                         | Editor scale step.                                                             |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| appearance        | string | AUTO                           | Light/dark appearance; AUTO follows the OS.                                    |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| rasterizer        | string | freetype                       | Glyph rasterization backend: edgeTable, freetype or native.                    |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| gamma             | float  | 2.2                            | Coverage gamma exponent of rasterized glyphs.                                  |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| contrast          | float  | 0.0                            | Coverage contrast of rasterized glyphs.                                        |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| embolden          | string | false                          | Synthetic embolden of rasterized glyphs: true or false.                        |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| history capacity  | int    | 10000                          | Lines of terminal history that the record keeps.                               |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| shell integration | bool   | true                           | Load the EVE shell hooks: OSC 7 and OSC 133 A, C and D.                        |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| start directory   | string | ~                              | Folder where the shell starts. ~ is the home folder.                           |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| shell             | string |                                | Shell program and its arguments. Empty: MSYS2 zsh on Windows, $SHELL on macOS. |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| msys runtime      | string | C:/msys64/usr/bin/msys-2.0.dll | MSYS2 runtime that eve-cygwinPTY loads for an MSYS2 shell. Windows only.       |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+
| cygwin runtime    | string | C:/cygwin64/bin/cygwin1.dll    | Cygwin runtime that eve-cygwinPTY loads for a Cygwin shell. Windows only.      |
+-------------------+--------+--------------------------------+--------------------------------------------------------------------------------+

## window

Window chrome configuration. Keys are lower-case words that the reader formats to the reserved
identifiers.

+---------+--------+----------------+-------------------------------------------------------+
| key     | type   | value          | description                                           |
+=========+========+================+=======================================================+
| mac     | string | backgroundBlur | macOS window visual effect style.                     |
+---------+--------+----------------+-------------------------------------------------------+
| win     | string | acrylic        | Windows window visual effect style.                   |
+---------+--------+----------------+-------------------------------------------------------+
| opacity | float  | 0.75           | Window background opacity (0.0 - 1.0).                |
+---------+--------+----------------+-------------------------------------------------------+
| blur    | int    | 20             | Background blur radius in pixels.                     |
+---------+--------+----------------+-------------------------------------------------------+
| padding | int    | 8              | Padding in pixels reserved around the window content. |
+---------+--------+----------------+-------------------------------------------------------+
| close   | int    | 16             | Size in pixels of the close button of a panel.        |
+---------+--------+----------------+-------------------------------------------------------+

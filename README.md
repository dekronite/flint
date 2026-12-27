<div align="center">
  <img src="images/flint.png" alt="Flint Editor" width="300">

  <h1>Flint</h1>

  <p><strong>A lightweight terminal text editor written in C.</strong></p>

  <img src="https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black">
  <img src="https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white">
  <img src="https://img.shields.io/badge/Terminal--Based-0f0f0f?style=for-the-badge&logo=gnometerminal&logoColor=white">
</div>

> Flint is an early-stage, terminal-based editor. It is usable for everyday
> editing, but is still under active development.

## Features

- Nano-style shortcut bar at the bottom that always shows the available keys
- Undo and redo, with typing grouped into sensible steps
- Selection with the keyboard or mouse, and copy, cut and paste
- Auto indentation that follows the language, and bracket matching
- Search and replace, with a prompt for every match or replace-all
- Several files open at once, in split windows if you like
- Line numbers (absolute or relative) and soft word wrap
- File explorer sidebar with icons, folding, resizing and hidden-file toggle
- Mouse support: click, scroll, and drag the sidebar border to resize it
- Syntax highlighting for more than 100 languages and file formats
- Image preview in Kitty, iTerm2 and Sixel terminals, with a plain fallback
- Muted 256-colour theme with pill-style status bar, and a 16-colour one for
  the Linux console
- Incremental search with match highlighting
- UTF-8 text with correct cursor movement, wide characters and combining marks
- Tab rendering with an 8-column tab stop
- Saves through a temporary file, so a failed write never truncates your file
- Unsaved-change protection when quitting or closing a file

## Build

Flint uses only the C standard library and POSIX/Linux terminal APIs.

```sh
make
```

This builds `./flint` with `-Wall -Wextra -pedantic -O2`. Run `make clean` to
remove the binary. Without `make`:

```sh
cc src/*.c -o flint
```

`make test` builds the editor and drives it in a pseudo-terminal. It needs
Python 3 and `pyte` (`pip install pyte`) and runs on Linux.

## Run

Open an empty buffer with the explorer showing:

```sh
./flint
```

Open one or more files:

```sh
./flint path/to/file another/file
```

If the file does not exist, Flint opens an empty buffer with that name and
creates the file when you save. With no argument the explorer opens in the
current directory.

Open a folder:

```sh
./flint path/to/folder
```

The folder becomes the working directory, so new files and `Ctrl-O` are
relative to it, and the explorer shows its name. `Ctrl-O` on a folder opens it
the same way. A name ending in `/` that is not there is reported, not created.

## Controls

| Key | Action |
| --- | --- |
| `Ctrl-S` | Save the current file (asks for a name if it has none, and before overwriting an existing file) |
| `Ctrl-F` | Search for text |
| `Ctrl-Z` | Undo |
| `Ctrl-Y` | Redo |
| `Ctrl-\` | Search and replace |
| `Ctrl-C` / `Ctrl-X` | Copy or cut the selection, or the whole line |
| `Ctrl-V` | Paste |
| `Ctrl-A` | Select everything |
| `Ctrl-Space` | Start a selection that the arrows extend |
| `Ctrl-G` | Go to a line, typed as `12` or `12:5` |
| `Ctrl-/` | Comment or uncomment the line or selection |
| `Alt-Up` / `Alt-Down` | Move the line or selection up or down |
| `Ctrl-U` / `Ctrl-D` | The same, for the Linux console and other terminals without Alt |
| Shift + arrows, Home, End, Page Up/Down | Select text |
| Tab / Shift-Tab | Indent or unindent the selected lines |
| `Ctrl-E` | Show, focus, or hide the file explorer |
| `Ctrl-O` | Open a file in a new buffer, or open a folder |
| `Ctrl-N` / `Ctrl-B` | Next or previous buffer |
| `Ctrl-P` | Quick open a file in the open folder |
| `Ctrl-K` | Close the buffer (asks if it has unsaved changes) |
| `Ctrl-W` | Window commands |
| `Ctrl-T` | View options |
| `Ctrl-Q` | Quit (four presses are required if any buffer has unsaved changes) |
| Arrow keys | Move the cursor |
| Home / End | Move to the start or end of the line |
| Page Up / Page Down | Move one screen |
| Enter | Insert a new line |
| Backspace / Delete | Delete characters |

### Windows

Press `Ctrl-W`, then:

| Key | Action |
| --- | --- |
| `-` | Split into two stacked windows |
| `\|` | Split side by side |
| Arrow keys | Move to the window in that direction |
| `x` | Close the window |

Each window keeps its own cursor, scroll position and status line. Clicking a
window focuses it, and the wheel scrolls the window under the pointer.

### View

Press `Ctrl-T`, then `N` to cycle line numbers (absolute, relative, off) or `W`
to toggle word wrap. Both are off at startup.

### Search

Type to jump to the first match. Use the arrow keys to move between matches,
Enter to stay on the current one, and Esc to return to where you started.
Search starts at the cursor, visits every match, is case sensitive and wraps
around the end of the file.

### Selection and clipboard

Typing, Enter, Backspace, Delete or a paste replaces the selected text, and Esc
or a plain cursor movement drops the selection. Where Shift with the arrows is
not sent, as on the Linux console, press `Ctrl-Space` and move instead; Esc
drops it. The clipboard belongs to Flint
and is not shared with the system. To paste from outside, use your terminal's
own paste, which arrives as a single undo step and is not re-indented.

### Indentation and brackets

Enter keeps the current line's indent. In brace languages it also indents after
`{`, `(` or `[`, and typing `}` lines it up with its opening brace. In Python,
Cython, Starlark, GDScript, Nim and YAML it indents after a `:` as well. Flint
uses tabs or spaces to match the file. A file with no indentation yet gets a
tab, except Python, Cython, Starlark and Nim (four spaces) and YAML (two). The
bracket at or before the cursor is highlighted together with its partner.

### Replace

`Ctrl-\` asks for the text to find, then the text to replace it with (leave it
empty to delete matches). Flint then walks the file from the top and shows each
match:

| Key | Action |
| --- | --- |
| `y` / Enter | Replace this match |
| `n` | Skip this match |
| `a` | Replace this and all remaining matches |
| Esc | Stop |

## Explorer

`Ctrl-E` opens the sidebar on the open folder, which is also the working
directory: going to the parent or setting a new root moves both. While it
has focus, it takes every key except `Ctrl-S`, `Ctrl-Q` and the buffer, window
and view commands.

| Key | Action |
| --- | --- |
| Up / Down | Move the selection |
| Right / Left | Expand or collapse a folder, or step to the parent |
| Enter | Open a file, or expand or collapse a folder |
| `+` / `-` | Make the sidebar wider or narrower |
| `h` | Show or hide hidden files |
| `r` | Refresh the tree |
| `u` / Backspace | Go to the parent directory |
| `c` | Make the selected folder the root |
| Esc | Give focus back to the text |

Opening a file puts it in its own buffer, or switches to it if it is already
open. The explorer closes automatically on terminals narrower than 35
columns.

`Ctrl-P` lists the files under the open folder, leaving out `.git`. Type a few
letters of a name or path to narrow the list, choose with the arrows, then press
Enter to open or Esc to close.

With two or more files open, a tab bar appears above the text. The current file
is highlighted, unsaved ones are marked, and clicking a tab switches to it.

## Mouse

In terminals that report SGR mouse events, clicking in the text moves the
cursor, dragging selects, clicking a file opens it, and clicking a folder
expands or collapses it.
The `-`, `+` and `x` buttons in the sidebar header resize and close it, and the
divider can be dragged. The wheel scrolls whichever side it is over. Hold Shift
while dragging to use the terminal's own selection instead.

## Appearance

Flint draws angled pills and file icons with [Nerd Font](https://www.nerdfonts.com/)
glyphs, so use a terminal font that includes them. Without one, set
`FLINT_PLAIN=1` to fall back to plain characters:

```sh
FLINT_PLAIN=1 ./flint
```

On the Linux console (`TERM=linux`) Flint switches by itself to a 16-colour
theme and ASCII markers, shows `^Space` in the shortcut bar, and clears the
screen when it exits.

## Images

PNG, JPEG, GIF, BMP and WebP files open as a picture instead of text. The
view is read only. Flint picks a protocol once at startup:

| Terminal | Protocol |
| --- | --- |
| Kitty, Ghostty | Kitty graphics |
| iTerm2, WezTerm | Inline images |
| Anything that answers the device attributes query with Sixel | Sixel |

Formats a protocol can't take directly are converted with `img2sixel`,
`chafa` or ImageMagick when one is installed. Without a supported terminal or
a converter, Flint shows a small card with the name, size and reason instead.
Inside tmux or screen images are not shown. Set `FLINT_IMAGE_PROTOCOL` to
`kitty`, `iterm2`, `sixel` or `none` to override detection.

## Syntax highlighting

Flint picks the language from the file name or extension and highlights
comments, strings, numbers, keywords and types.

| Group | Languages |
| --- | --- |
| Systems | C, C++, Objective-C, D, Rust, Go, Zig, V, Nim, Fortran, COBOL, Pascal, Ada, Assembly, LLVM IR, WebAssembly |
| JVM, .NET and mobile | Java, Kotlin, Scala, Groovy, C#, F#, Visual Basic, Swift, Dart, Apex |
| Web | JavaScript, TypeScript, CoffeeScript, ActionScript, Haxe, HTML, XML, CSS, SCSS, Less, Stylus, Vue, Svelte, Astro, PHP, Hack |
| Templates | Pug, Haml, ERB, Handlebars, Jinja |
| Scripting | Python, Cython, Starlark, Ruby, Crystal, Perl, Raku, Lua, Tcl, AWK, GDScript, QML, AutoHotkey, AppleScript |
| Shells | Shell, Fish, Nushell, PowerShell, Batch |
| Functional | Haskell, PureScript, Elm, OCaml, Standard ML, Reason, ReScript, Erlang, Elixir, Gleam, Clojure, Common Lisp, Scheme, Racket, Emacs Lisp, Idris, Lean |
| Data and science | R, Julia, MATLAB, SAS, Stata, SQL, Cypher, GraphQL, Protobuf, Thrift |
| GPU, hardware and contracts | GLSL, HLSL, CUDA, Verilog, VHDL, Solidity |
| Other languages | Smalltalk, Prolog, Forth, Vimscript |
| Documents | Markdown, reStructuredText, AsciiDoc, Org, LaTeX, BibTeX, Typst |
| Config and build | JSON, JSONC, YAML, TOML, INI, dotenv, Makefile, CMake, Meson, Ninja, Dockerfile, Terraform, Nix, Puppet, nginx, Apache, ignore files, diffs |

Where an extension is shared, `.m` opens as MATLAB, `.mm` as Objective-C, `.pl`
as Perl (use `.pro` for Prolog) and `.v` as Verilog. Scripts without an
extension are not detected from their `#!` line.

The highlighter is deliberately simple, so it does not parse nested languages
such as JavaScript inside HTML. To add a language or a keyword, edit the table
in `src/languages.c`.

## Current limitations

- The clipboard is internal to Flint
- Indentation does not follow block keywords such as `then` or `do`
- Bracket matching looks at most 10,000 lines away
- A file with mixed line endings keeps each `\r` as part of its line
- Undo history is limited to 10,000 steps and 32 MB per buffer
- Invalid UTF-8 bytes are shown as `?` and written back unchanged
- Terminals smaller than 16x4 only show a "Terminal too small" notice
- No configuration file
- Designed for Linux/POSIX terminals

## Contributing

Bug reports and feature requests are welcome through
[GitHub Issues](https://github.com/dekronite/flint/issues).

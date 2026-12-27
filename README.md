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

## What it does

Flint is for editing files without leaving the terminal. It works much like nano, with a bar at the bottom showing the main keys, so you don't need to memorise anything to get started.

It has undo and redo, search and replace, selection with the keyboard or mouse, auto indentation, bracket matching and syntax highlighting for more than 100 languages and file formats. You can keep several files open, split the screen, browse a folder in the sidebar and preview images in terminals that support it. UTF-8, including wide characters and combining marks, is handled properly.

Saves go through a temporary file, so a failed write won't truncate your original. Flint also warns you before you throw away unsaved changes.

## Building

You only need a C compiler and a Linux or POSIX system. There are no other libraries to install.

```sh
make
```

This produces `./flint`. Use `make clean` to remove it, or compile without make using `cc src/*.c -o flint`.

`make test` runs the editor inside a pseudo-terminal. It runs on Linux and needs Python 3 and `pyte` (`pip install pyte`).

## Running

```sh
./flint                    # empty buffer, explorer open
./flint notes.txt main.c   # open files
./flint path/to/folder     # open a folder
```

A file that doesn't exist yet is created when you first save it. Opening a folder makes it the working directory, so new files and `Ctrl-O` are relative to it. A name ending in `/` that doesn't exist is reported rather than created.

## Keys

| Key | Action |
| --- | --- |
| `Ctrl-S` | Save (asks before overwriting another file) |
| `Ctrl-Q` | Quit (press four times to discard unsaved changes) |
| `Ctrl-O` | Open a file or folder |
| `Ctrl-P` | Quick open by name |
| `Ctrl-N` / `Ctrl-B` | Next or previous file |
| `Ctrl-K` | Close the current file |
| `Ctrl-Z` / `Ctrl-Y` | Undo or redo |
| `Ctrl-C` / `Ctrl-X` / `Ctrl-V` | Copy, cut or paste (copy and cut take the whole line if nothing is selected) |
| `Ctrl-A` | Select all |
| `Ctrl-Space` | Start selecting with the arrow keys |
| `Ctrl-F` | Search |
| `Ctrl-\` | Search and replace |
| `Ctrl-G` | Go to a line, such as `12` or `12:5` |
| `Ctrl-/` | Comment or uncomment |
| `Alt-Up` / `Alt-Down` | Move lines (`Ctrl-U` / `Ctrl-D` if your terminal has no Alt) |
| `Ctrl-E` | Show, focus or hide the explorer |
| `Ctrl-W` | Window commands |
| `Ctrl-T` | View options |

The arrows, Home, End and Page Up/Down move around as you'd expect, and holding Shift with them selects text. Tab and Shift-Tab indent or unindent a selection.

## Editing

**Search** jumps to matches as you type. The arrows move between them, Enter stays where you are and Esc takes you back to where you started. It is case sensitive and wraps around the file.

**Replace** asks what to find and what to put there (leave it empty to delete). It then goes through the file from the top: press `y` or Enter to replace a match, `n` to skip it, `a` to replace all that remain, or Esc to stop.

**Selection** is replaced when you type or paste, and dropped with Esc or a normal cursor movement. On terminals that don't send Shift with the arrows, such as the Linux console, use `Ctrl-Space`. The clipboard is Flint's own and isn't shared with the system. To paste from another program, use your terminal's paste. It undoes in one step and isn't re-indented.

**Indentation** carries over when you press Enter, and goes up a level after an opening bracket, or after a colon in languages like Python and YAML. Flint follows the file's existing tabs or spaces. In a new file it uses tabs, except for Python, Cython, Starlark and Nim (four spaces) and YAML (two).

## Windows and view

Press `Ctrl-W`, then `-` to split into top and bottom, `|` to split side by side, an arrow key to move between windows or `x` to close one. Each window keeps its own cursor and scroll position.

Press `Ctrl-T`, then `N` to switch line numbers between absolute, relative and off, or `W` to toggle word wrap. Both start off.

When more than one file is open, a tab bar appears at the top. Unsaved files are marked.

## File explorer

`Ctrl-E` opens a sidebar showing the current folder. Use Up and Down to move, Right and Left to expand or collapse folders, and Enter to open. While the sidebar has focus:

- `u` or Backspace goes to the parent directory, and `c` makes the selected folder the root
- `h` shows hidden files and `r` refreshes the list
- `+` and `-` change the width
- Esc returns to the text

Changing the root also changes the working directory. The sidebar closes itself on terminals narrower than 35 columns.

## Mouse

If your terminal reports SGR mouse events, you can click to place the cursor, drag to select, scroll with the wheel, click tabs and windows to switch to them, and use the sidebar. Drag the sidebar's edge to resize it. Hold Shift while dragging to use your terminal's own selection instead.

## Fonts and colours

The icons and rounded status bar need a [Nerd Font](https://www.nerdfonts.com/). If you don't have one, run Flint with plain characters:

```sh
FLINT_PLAIN=1 ./flint
```

On the Linux console Flint switches to a 16-colour theme and ASCII markers automatically.

## Images

PNG, JPEG, GIF, BMP and WebP files open as read-only pictures. This works in Kitty, Ghostty, iTerm2, WezTerm and terminals with Sixel support. Some formats need `img2sixel`, `chafa` or ImageMagick to convert them. If the image can't be shown, you get its name, size and the reason. Images aren't shown inside tmux or screen.

To override the detection, set `FLINT_IMAGE_PROTOCOL` to `kitty`, `iterm2`, `sixel` or `none`.

## Syntax highlighting

The language is chosen from the file name or extension. Common ones like C, C++, Rust, Go, Java, C#, Python, JavaScript, TypeScript, HTML, CSS, shell scripts, SQL, Markdown, JSON, YAML and Dockerfiles are covered, along with many less common ones.

A few extensions are shared: `.m` opens as MATLAB, `.mm` as Objective-C, `.pl` as Perl (use `.pro` for Prolog) and `.v` as Verilog. Scripts without an extension aren't detected from their `#!` line.

The highlighter is deliberately simple and doesn't handle one language nested inside another, such as JavaScript in HTML. To add a language or keyword, edit the table in `src/languages.c`.

## Limitations

- No configuration file
- Indentation doesn't follow block words such as `then` or `do`
- Bracket matching only looks 10,000 lines away
- Files with mixed line endings keep the stray `\r` characters in the line
- Undo history is limited to 10,000 steps and 32 MB per file
- Invalid UTF-8 bytes show as `?` but are saved unchanged
- The terminal must be at least 16x4

## Contributing

Bug reports and feature requests are welcome on [GitHub Issues](https://github.com/dekronite/flint/issues).

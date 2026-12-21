<div align="center">
  <img src="images/flint.png" alt="Flint Editor" width="300">

  <h1>Flint</h1>

  <p><strong>A lightweight terminal text editor written in C.</strong></p>

  <img src="https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black">
  <img src="https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white">
  <img src="https://img.shields.io/badge/Terminal--Based-0f0f0f?style=for-the-badge&logo=gnometerminal&logoColor=white">
</div>

> Flint is an early-stage, terminal-based editor. It is usable for basic
> editing, but is still under active development.

## Features

- Open and edit text files from the terminal
- Insert and delete characters and lines
- Navigate with arrow keys, Home, End, and Page Up/Page Down
- Save to an existing file or prompt for a filename
- Incremental search with match highlighting
- Tab rendering with an 8-column tab stop
- Syntax highlighting for C, C++, and header files
- Unsaved-change protection when quitting
- Nano-style shortcut bar at the bottom that always shows the available keys

## Build

Flint uses only the C standard library and POSIX/Linux terminal APIs. Compile
it with:

```sh
cc main.c -o flint
```

For a warning-enabled build:

```sh
cc -Wall -Wextra -pedantic main.c -o flint
```

## Run

Open an empty buffer:

```sh
./flint
```

Open a file:

```sh
./flint path/to/file
```

If the file does not exist, Flint exits with an error. Use an empty buffer and
save it to create a new file.

## Controls

| Key | Action |
| --- | --- |
| Arrow keys | Move the cursor |
| Home / End | Move to the start or end of the current line |
| Page Up / Page Down | Move one screen |
| Enter | Insert a new line |
| Backspace / Delete | Delete characters |
| `Ctrl-S` | Save the current file |
| `Ctrl-F` | Search for text |
| `Ctrl-Q` | Quit (three presses are required with unsaved changes) |

When searching, use the arrow keys to move between matches. Press Enter or
Escape to finish the search.

## Syntax highlighting

Flint recognizes `.c`, `.h`, and `.cpp` files. It highlights comments,
strings, numbers, and C/C++ keywords.

## Current limitations

- Designed for Linux/POSIX terminals
- No configuration file support
- No copy/paste or undo/redo commands
- Single-file editing only
- No mouse support

## Contributing

Bug reports and feature requests are welcome through
[GitHub Issues](https://github.com/dekronite/flint/issues).


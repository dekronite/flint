Flint -- a small terminal text editor
=====================================

Flint is a small text editor for the terminal, written in C.  It is
modelled on nano: a handful of simple commands, with the keys that are
available always listed at the bottom of the screen.  On top of that it
has a file explorer in a sidebar, mouse support, and syntax
highlighting for C.

Flint is early-stage software and is still under active development.
It is usable for everyday editing, but expect rough edges.


Building
--------

Flint needs a C compiler and a POSIX system.  It uses nothing but the C
library, and expects a terminal that understands xterm-style escape
sequences.  To build it:

    make

This builds ./flint with -Wall -Wextra -pedantic.  Use "make clean" to
remove the binary.  Without make, the same can be done by hand:

    cc *.c -o flint


Running
-------

    ./flint [file]

With a file name, Flint opens that file.  Without one, it starts with
an empty buffer and the explorer open, so that a file can be picked.
To create a new file, start Flint without a name, type, and press
Ctrl-S; Flint asks for a name to save under.

If the named file does not exist, Flint prints an error and exits.


The screen
----------

The bottom of the screen follows the layout used by nano.  From the
top it holds the status bar, a line for messages and prompts, and two
rows of shortcuts.

The status bar shows the file name, the number of lines, "(modified)"
when there are unsaved changes, the file type, and the current line.

The shortcut rows change with what Flint is doing.  There is one set
for editing, one for when the explorer has focus, and one each for the
search and "Save as" prompts.  They are hidden on terminals less than
10 rows high.


Keys
----

    Ctrl-S          Save the file.  If it has no name yet, ask for one.
    Ctrl-F          Search for text.
    Ctrl-E          Show, focus or hide the file explorer.
    Ctrl-Q          Quit.

    Arrow keys      Move the cursor.
    Home, End       Go to the start or end of the line.
    Page Up/Down    Move by one screen.
    Enter           Break the line at the cursor.
    Backspace       Delete the character before the cursor.
    Delete          Delete the character under the cursor.

If the buffer has unsaved changes, Ctrl-Q has to be pressed four times
in a row to quit.  Any other key starts the count again.

Ctrl-F asks for a search string and jumps to the first match as you
type.  The arrow keys move to the previous or next match, and the
search wraps around the end of the file.  Enter stops at the current
match; Esc goes back to where the search started.  The search is case
sensitive.


The explorer
------------

Ctrl-E opens the explorer, a file tree down the left side of the
screen.  It starts in the directory Flint was run from.  Pressing
Ctrl-E again while it is open but not focused moves focus to it, and
pressing it once more hides it.

While the explorer has focus, every key goes to it except Ctrl-S and
Ctrl-Q.

    Up, Down        Move the selection.
    Page Up/Down    Move by one screen.
    Home, End       Go to the first or last entry.
    Right           Expand a folder; on an expanded one, step inside.
    Left            Collapse a folder; otherwise go to the parent.
    Enter           Open a file, or expand or collapse a folder.
    +, -            Make the sidebar wider or narrower.
    h               Show or hide hidden files.
    r               Read the tree from disk again.
    u, Backspace    Make the parent directory the root of the tree.
    c               Make the selected folder the root of the tree.
    Esc             Give focus back to the text, leaving it open.
    Ctrl-E          Hide the explorer.

Opening a file from the explorer replaces the file being edited.  If
that file has unsaved changes, Flint warns you first; press Enter a
second time to throw the changes away.  Saving refreshes the tree.

The explorer is closed automatically on terminals narrower than 35
columns.


Mouse
-----

Flint uses the mouse in terminals that report xterm-style (SGR) mouse
events.  Clicking in the text moves the cursor.  Clicking a file in the
explorer opens it, and clicking a folder expands or collapses it.  The
[-], [+] and [x] buttons on the explorer's title bar narrow, widen and
close it.  The border between the explorer and the text can be dragged
to resize the sidebar.  The wheel scrolls whichever side it is over.

Because Flint turns on mouse reporting, most terminals need Shift held
down to select text with the mouse for copying.


Syntax highlighting
-------------------

Files ending in .c, .h or .cpp are highlighted: comments, strings,
numbers, keywords and basic types.  Tabs are shown with an 8-column
tab stop.


Known limitations
-----------------

  - There is no undo, redo, cut, copy, paste or replace.
  - Only one file can be open at a time.
  - Saving under a new name does not ask before overwriting a file that
    already has that name.
  - Text is handled byte by byte; multibyte UTF-8 characters are not
    treated specially.
  - Lines are always written with LF endings, so CRLF files are
    converted when saved.
  - There is no configuration file.
  - It is written for Linux and other POSIX systems.


Source files
------------

    main.c          start-up and the main loop
    terminal.c      raw mode, key reading, window size and layout
    input.c         key handling and prompts
    output.c        drawing the screen, status bar and shortcut rows
    edit.c          inserting and deleting text
    row.c           rows, tabs and rendering
    fileio.c        loading and saving files
    find.c          search
    syntax.c        syntax highlighting
    fm.c            the explorer: the tree and its actions
    fm_ui.c         the explorer: drawing, keys and mouse
    abuf.c          the buffer the screen is built in
    flint.h         shared declarations


Bug reports
-----------

Bug reports and feature requests are welcome at
https://github.com/dekronite/flint/issues

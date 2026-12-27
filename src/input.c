#include "flint.h"

char *editorPrompt(char *prompt, int help, void (*callback)(char *, int)) {
	size_t bufsize = 128;
	char *buf = malloc(bufsize);

	size_t buflen = 0;
	buf[0] = '\0';

	E.help_ctx = help;

	while (1) {
		editorSetStatusMessage(prompt, buf);
		editorRefreshScreen();

		int c = editorReadKey();
		if (c == MOUSE_EVENT || c >= IGNORED_KEY) continue;
		if (c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE) {
			if (buflen != 0) {
				do buflen--; while (buflen && UTF8_CONT(buf[buflen]));
				buf[buflen] = '\0';
			}
		} else if (c == '\x1b') {
			E.help_ctx = HELP_EDITOR;
			editorSetStatusMessage("");
			if (callback) callback(buf, c);
			free(buf);
			return NULL;
		} else if (c == '\r') {
			if (buflen != 0 || help == HELP_REPLACE_WITH) {
				E.help_ctx = HELP_EDITOR;
				editorSetStatusMessage("");
				if (callback) callback(buf, c);
				return buf;
			}
		} else if (c >= 32 && c < 256 && c != 127) {
			if (buflen == bufsize - 1) {
				bufsize *= 2;
				buf = realloc(buf, bufsize);
			}
			buf[buflen++] = c;
			buf[buflen] = '\0';
		}

		if (callback) callback(buf, c);
	}
}

void editorClampCursor(void) {
	if (E.cy < 0) E.cy = 0;
	if (E.cy > E.numrows) E.cy = E.numrows;
	int rowlen = (E.cy < E.numrows) ? E.row[E.cy].size : 0;
	if (E.cx > rowlen) E.cx = rowlen;
	if (E.cx < 0) E.cx = 0;
}

static void editorMoveCursor(int key) {
	erow *row = (E.cy >= E.numrows) ? NULL : &E.row[E.cy];

	switch (key) {
		case ARROW_LEFT:
			E.wantrx = -1;
			if (E.cx != 0 && row) {
				E.cx = editorRowPrevCx(row, E.cx);
			} else if (E.cy > 0) {
				E.cy--;
				E.cx = E.row[E.cy].size;
			}
			break;
		case ARROW_RIGHT:
			E.wantrx = -1;
			if (row && E.cx < row->size) {
				E.cx += utf8CharLen(&row->chars[E.cx], row->size - E.cx);
			} else if (row && E.cx == row->size) {
				E.cy++;
				E.cx = 0;
			}
			break;
		case ARROW_UP:
		case ARROW_DOWN:
			if (E.wrap) {
				wrapMove(key == ARROW_UP ? -1 : 1);
				break;
			}
			if (E.wantrx < 0) E.wantrx = row ? editorRowCxToRx(row, E.cx) : 0;
			if (key == ARROW_UP) {
				if (E.cy != 0) E.cy--;
			} else if (E.cy < E.numrows) {
				E.cy++;
			}
			row = (E.cy >= E.numrows) ? NULL : &E.row[E.cy];
			E.cx = row ? editorRowRxToCx(row, E.wantrx) : 0;
			break;
	}

	editorClampCursor();
}

static void replaceSelection(int c) {
	undoGroupBegin();
	selectionDelete();
	if (c == '\r') {
		editorNewlineIndent();
	} else {
		editorInsertChar(c);
		int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
		while (more-- > 0) editorInsertChar(editorReadKey());
	}
	undoGroupEnd();
}

/* Reads the second key of a two-key command, showing its choices. */
static int readMenuKey(int help, const char *title) {
	E.help_ctx = help;
	editorSetStatusMessage("%s", title);
	editorRefreshScreen();

	int c;
	do {
		c = editorReadKey();
		if (c == PASTE_START) editorBracketedPaste(0);
	} while (c == MOUSE_EVENT || c >= IGNORED_KEY);

	E.help_ctx = HELP_EDITOR;
	editorSetStatusMessage("");
	return c;
}

static void windowCommand(void) {
	int c = readMenuKey(HELP_WINDOW, "Window");
	switch (c) {
		case '-':
		case '|':
			winSplit(c);
			break;
		case 'x':
			winCloseFocused();
			break;
		case ARROW_UP:
		case ARROW_DOWN:
		case ARROW_LEFT:
		case ARROW_RIGHT:
			winMove(c);
			break;
	}
}

static void viewCommand(void) {
	int c = readMenuKey(HELP_VIEW, "View");
	if (c == 'n' || c == 'N') {
		E.linenum = (E.linenum + 1) % 3;
	} else if (c == 'w' || c == 'W') {
		E.wrap = !E.wrap;
		editorSetStatusMessage("Word wrap %s", E.wrap ? "on" : "off");
	}
}

/* Keys that work from the explorer and on images too. */
static int isBufferKey(int c) {
	return c == CTRL_KEY('o') || c == CTRL_KEY('n') || c == CTRL_KEY('p') ||
		   c == CTRL_KEY('b') ||
		   c == CTRL_KEY('k') || c == CTRL_KEY('w') ||
		   c == CTRL_KEY('t');
}

void editorProcessKeypress(void) {
	static int quit_times = FLINT_QUIT_TIMES;

	int c = selectionKey(editorReadKey());

	if (c != ARROW_UP && c != ARROW_DOWN && c != PAGE_UP && c != PAGE_DOWN)
		E.wantrx = -1;

	if (c == PASTE_START) {
		int editable = !(E.fm.visible && E.fm.focused) && !E.image.active;
		editorBracketedPaste(editable);
		editorClampCursor();
		quit_times = FLINT_QUIT_TIMES;
		return;
	}

	if (c == MOUSE_EVENT) {
		fmHandleMouse();
		return;
	}

	if (E.fm.visible && E.fm.focused && c != CTRL_KEY('q') &&
			c != CTRL_KEY('s') && c != FM_TOGGLE_KEY && !isBufferKey(c)) {
		fmProcessKey(c);
		quit_times = FLINT_QUIT_TIMES;
		return;
	}

	if (isBufferKey(c)) {
		if (c != CTRL_KEY('t')) E.fm.focused = 0;
		if (c == CTRL_KEY('t')) viewCommand();
		else if (c == CTRL_KEY('w')) windowCommand();
		else if (c == CTRL_KEY('o')) bufOpenPrompt();
		else if (c == CTRL_KEY('k')) bufClose();
		else if (c == CTRL_KEY('p')) quickOpen();
		else bufCycle(c == CTRL_KEY('n') ? 1 : -1);
		quit_times = FLINT_QUIT_TIMES;
		return;
	}

	if (E.image.active && c != CTRL_KEY('q') && c != FM_TOGGLE_KEY) {
		switch (c) {
			case ARROW_UP:
			case ARROW_DOWN:
			case ARROW_LEFT:
			case ARROW_RIGHT:
			case HOME_KEY:
			case END_KEY:
			case PAGE_UP:
			case PAGE_DOWN:
			case CTRL_KEY('l'):
			case IGNORED_KEY:
			case '\x1b':
				break;
			default:
				editorSetStatusMessage("Images can't be edited");
				break;
		}
		return;
	}

	switch (c) {
		case FM_TOGGLE_KEY:
			fmToggle();
			break;

		case '\r':
			if (selectionActive()) replaceSelection(c);
			else editorNewlineIndent();
			break;

		case CTRL_KEY('a'):
			selectionAll();
			break;

		case SHIFT_TAB:
			selectionIndent(-1, indentUnit());
			break;

		case CTRL_KEY('q'):
			if (bufDirtyCount() && quit_times > 0) {
				int n = bufDirtyCount();
				editorSetStatusMessage("WARNING!!! %d unsaved file%s. "
					"Press Ctrl-Q %d more times to quit.", n, n == 1 ? "" : "s",
					quit_times);
				quit_times--;
				return;
			}
			imageClose();
			exit(0);
			break;

		case CTRL_KEY('s'):
			editorSave();
			break;

		case HOME_KEY:
			E.cx = 0;
			break;

		case END_KEY:
			if (E.cy < E.numrows)
				E.cx = E.row[E.cy].size;
			break;

		case CTRL_KEY('c'):
			editorCopy();
			break;

		case CTRL_KEY('x'):
			editorCut();
			break;

		case CTRL_KEY('v'):
			editorPaste();
			break;

		case CTRL_KEY('z'):
			editorUndo();
			break;

		case CTRL_KEY('y'):
			editorRedo();
			break;

		case CTRL_KEY('f'):
			editorFind();
			break;

		case 0x1f:          /* Ctrl-/ */
			editorToggleComment();
			break;

		case CTRL_KEY('g'):
			editorGoToLine();
			break;

		/* ^U and ^D for consoles that send no Alt with the arrows */
		case ALT_UP:
		case CTRL_KEY('u'):
			editorMoveLines(-1);
			break;

		case ALT_DOWN:
		case CTRL_KEY('d'):
			editorMoveLines(1);
			break;

		case CTRL_KEY('\\'):
			editorReplace();
			break;

		case BACKSPACE:
		case CTRL_KEY('h'):
		case DEL_KEY:
			if (selectionActive()) {
				undoBegin(UNDO_OTHER);
				selectionDelete();
				undoEnd();
				break;
			}
			if (c == DEL_KEY) editorMoveCursor(ARROW_RIGHT);
			editorDelChar();
			break;

		case PAGE_UP:
		case PAGE_DOWN:
			{
				if (E.wrap) {
					for (int i = 0; i < E.screenrows; i++)
						editorMoveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
					break;
				}
				if (E.wantrx < 0)
					E.wantrx = (E.cy < E.numrows) ? editorRowCxToRx(&E.row[E.cy], E.cx) : 0;
				if (c == PAGE_UP) {
					E.cy = E.rowoff;
				} else if (c == PAGE_DOWN) {
					E.cy = E.rowoff + E.screenrows - 1;
					if (E.cy > E.numrows) E.cy = E.numrows;
				}

				editorClampCursor();
				int times = E.screenrows;
				while (times-- > 0)
					editorMoveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
			}
			break;

		case ARROW_UP:
		case ARROW_DOWN:
		case ARROW_LEFT:
		case ARROW_RIGHT:
			editorMoveCursor(c);
			break;

		case CTRL_KEY('l'):
		case '\x1b':
		case IGNORED_KEY:
			break;

		default:
			if (c == '\t' && selectionActive()) selectionIndent(1, indentUnit());
			else if (c == '\t' || (c >= 32 && c < 256)) {
				if (selectionActive()) replaceSelection(c);
				else editorTypeChar(c);
			}
			break;
	}

	editorClampCursor();
	quit_times = FLINT_QUIT_TIMES;
}
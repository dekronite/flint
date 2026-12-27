#include "flint.h"

static int on, dragging, marking;
static int ax, ay;

static void anchorAtCursor(void) {
	ax = E.cx;
	ay = E.cy;
	on = 1;
}

void selectionClear(void) {
	on = 0;
	dragging = 0;
	marking = 0;
}

static int selectionRange(int *sy, int *sx, int *ey, int *ex) {
	if (!on) return 0;
	int y = ay > E.numrows ? E.numrows : ay;
	int len = y < E.numrows ? E.row[y].size : 0;
	int x = ax > len ? len : ax;
	if (y == E.cy && x == E.cx) return 0;

	int forward = y < E.cy || (y == E.cy && x < E.cx);
	*sy = forward ? y : E.cy;
	*sx = forward ? x : E.cx;
	*ey = forward ? E.cy : y;
	*ex = forward ? E.cx : x;
	return 1;
}

int selectionActive(void) {
	int sy, sx, ey, ex;
	return selectionRange(&sy, &sx, &ey, &ex);
}

void selectionAll(void) {
	if (E.numrows == 0) return;
	ax = ay = 0;
	on = 1;
	E.cy = E.numrows - 1;
	E.cx = E.row[E.cy].size;
}

char *selectionText(int *len) {
	int sy, sx, ey, ex;
	if (!selectionRange(&sy, &sx, &ey, &ex)) return NULL;

	size_t size = 1;
	for (int y = sy; y <= ey && y < E.numrows; y++) size += E.row[y].size + 1;
	char *text = malloc(size);
	if (!text) return NULL;

	int n = 0;
	for (int y = sy; y <= ey && y < E.numrows; y++) {
		int from = y == sy ? sx : 0;
		int to = y == ey ? ex : E.row[y].size;
		memcpy(text + n, E.row[y].chars + from, to - from);
		n += to - from;
		if (y < ey) text[n++] = '\n';
	}
	*len = n;
	return text;
}

void selectionDelete(void) {
	int sy, sx, ey, ex;
	if (!selectionRange(&sy, &sx, &ey, &ex)) return;
	selectionClear();
	if (sy >= E.numrows) return;

	if (sy == ey) {
		editorRowSplice(&E.row[sy], sx, ex - sx, "", 0);
	} else if (ey == E.numrows) {
		int keep = sx > 0;
		if (keep) editorRowSplice(&E.row[sy], sx, E.row[sy].size - sx, "", 0);
		while (E.numrows > sy + keep) editorDelRow(E.numrows - 1);
	} else {
		editorRowSplice(&E.row[sy], sx, E.row[sy].size - sx,
						E.row[ey].chars + ex, E.row[ey].size - ex);
		for (int y = ey; y > sy; y--) editorDelRow(y);
	}
	E.cy = sy;
	E.cx = sx;
}

void selectionIndent(int dir, const char *unit) {
	int sy, sx, ey, ex;
	if (!selectionRange(&sy, &sx, &ey, &ex)) sy = ey = E.cy;
	else if (ex == 0 && ey > sy) ey--;

	int unitlen = strlen(unit);
	int width = unit[0] == ' ' ? unitlen : 4;

	undoGroupBegin();
	for (int y = sy; y <= ey && y < E.numrows; y++) {
		erow *row = &E.row[y];
		int delta = 0;
		if (dir > 0) {
			if (row->size == 0) continue;
			editorRowSplice(row, 0, 0, unit, unitlen);
			delta = unitlen;
		} else {
			int n = 0;
			if (row->size && row->chars[0] == '\t') n = 1;
			else while (n < width && n < row->size && row->chars[n] == ' ') n++;
			if (!n) continue;
			editorRowSplice(row, 0, n, "", 0);
			delta = -n;
		}
		if (y == E.cy && E.cx > 0) E.cx = E.cx + delta > 0 ? E.cx + delta : 0;
		if (on && y == ay && ax > 0) ax = ax + delta > 0 ? ax + delta : 0;
	}
	undoGroupEnd();
}

/* The rows that line commands work on: those of the selection, or the
 * cursor's. A selection ending at the start of a row leaves that row out. */
void selectionLines(int *sy, int *ey) {
	int sx, ex;
	if (!selectionRange(sy, &sx, ey, &ex)) *sy = *ey = E.cy;
	else if (ex == 0 && *ey > *sy) (*ey)--;
	if (*ey > E.numrows - 1) *ey = E.numrows - 1;
}

/* Keeps the cursor and anchor on their text after row y gained (or lost)
 * delta bytes at column at. */
void selectionShift(int y, int at, int delta) {
	if (y == E.cy && E.cx > at) E.cx = E.cx + delta > at ? E.cx + delta : at;
	if (on && y == ay && ax > at) ax = ax + delta > at ? ax + delta : at;
}

/* Follows lines that have moved by dir. */
void selectionMoveRows(int dir) {
	E.cy += dir;
	if (on) ay += dir;
}

int selectionSpan(erow *row, int *from, int *to, int *eol) {
	int sy, sx, ey, ex;
	if (!selectionRange(&sy, &sx, &ey, &ex)) return 0;
	if (row->idx < sy || row->idx > ey) return 0;
	*from = row->idx == sy ? editorRowCxToRidx(row, sx) : 0;
	*to = row->idx == ey ? editorRowCxToRidx(row, ex) : row->rsize;
	*eol = row->idx < ey;
	return 1;
}

int selectionKey(int c) {
	int shifted = 1, key = c;
	switch (c) {
		case SHIFT_LEFT: key = ARROW_LEFT; break;
		case SHIFT_RIGHT: key = ARROW_RIGHT; break;
		case SHIFT_UP: key = ARROW_UP; break;
		case SHIFT_DOWN: key = ARROW_DOWN; break;
		case SHIFT_HOME: key = HOME_KEY; break;
		case SHIFT_END: key = END_KEY; break;
		case SHIFT_PAGE_UP: key = PAGE_UP; break;
		case SHIFT_PAGE_DOWN: key = PAGE_DOWN; break;
		default: shifted = 0; break;
	}

	if (c == MOUSE_EVENT) return key;
	if ((E.fm.visible && E.fm.focused) || E.image.active)
		return c == MARK_KEY ? IGNORED_KEY : key;

	/* Ctrl-Space: for terminals that send no Shift with the arrows */
	if (c == MARK_KEY) {
		anchorAtCursor();
		marking = 1;
		editorSetStatusMessage("Selecting: move to extend, Esc to stop");
		return IGNORED_KEY;
	}

	if (shifted) {
		if (!on) anchorAtCursor();
		return key;
	}

	switch (c) {
		case ARROW_LEFT:
		case ARROW_RIGHT:
		case ARROW_UP:
		case ARROW_DOWN:
		case HOME_KEY:
		case END_KEY:
		case PAGE_UP:
		case PAGE_DOWN:
			if (!marking) selectionClear();
			break;
		case IGNORED_KEY:
			break;
		case '\x1b':
		case CTRL_KEY('z'):
		case CTRL_KEY('y'):
		case CTRL_KEY('f'):
		case CTRL_KEY('\\'):
			selectionClear();
			break;
		default:
			marking = 0;
			if (!selectionActive()) selectionClear();
			break;
	}
	return c;
}

/* A click has just placed the cursor: dragging from here selects. */
void selectionStartDrag(void) {
	anchorAtCursor();
	dragging = 1;
}

/* Returns 1 when the event was a drag of the selection. */
int selectionMouse(void) {
	if (E.mouse_b & 64) {
		selectionClear();
		return 0;
	}
	if (!E.mouse_press) {
		dragging = 0;
		return 0;
	}
	if ((E.mouse_b & 3) != 0) return 0;

	if (E.mouse_b & 32) {
		if (!dragging) return 0;
		winDrag(E.mouse_x - 1, E.mouse_y - 1);
		return 1;
	}
	selectionClear();
	return 0;
}

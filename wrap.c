#include "flint.h"

/* Screen line that starts at render index ridx and column col. Sets where it
 * ends and returns 1 when the row carries on below it. Lines break after the
 * last space that fits. */
static int nextLine(const erow *row, int width, int ridx, int col,
					int *end_ridx, int *end_col) {
	int i = ridx, c = col, brk = -1, brkcol = 0;
	while (i < row->rsize) {
		int len = utf8CharLen(&row->render[i], row->rsize - i);
		int w = utf8CharWidth(&row->render[i], len);
		if (c + w - col > width && i > ridx) break;
		if (row->render[i] == ' ') {
			brk = i + len;
			brkcol = c + w;
		}
		i += len;
		c += w;
	}

	int more = i < row->rsize;
	if (more && brk > ridx) {
		i = brk;
		c = brkcol;
	}
	*end_ridx = i;
	*end_col = c;
	/* a full last line leaves no room for the cursor, so it gets one more */
	return more || (ridx < row->rsize && c - col >= width);
}

/* Columns covered by screen line sub of a row. Returns 1 when another
 * screen line follows. */
int wrapLine(int filerow, int sub, int *start, int *end) {
	*start = *end = 0;
	if (filerow >= E.numrows) return 0;

	const erow *row = &E.row[filerow];
	int ridx = 0, col = 0;
	for (int k = 0;; k++) {
		int end_ridx, end_col;
		int more = nextLine(row, E.screencols, ridx, col, &end_ridx, &end_col);
		if (k == sub || !more) {
			*start = col;
			*end = end_col;
			return more;
		}
		ridx = end_ridx;
		col = end_col;
	}
}

static int lineCount(int filerow) {
	int n = 1, start, end;
	if (filerow >= E.numrows) return 1;

	const erow *row = &E.row[filerow];
	int ridx = 0, col = 0;
	while (nextLine(row, E.screencols, ridx, col, &start, &end)) {
		ridx = start;
		col = end;
		n++;
	}
	return n;
}

/* The screen line of a row that holds column rx. */
static int wrapFind(int filerow, int rx) {
	int sub = 0, start, end;
	while (wrapLine(filerow, sub, &start, &end) && rx >= end) sub++;
	return sub;
}

static int wrapBack(int *filerow, int *sub) {
	if (*sub > 0) {
		(*sub)--;
	} else if (*filerow > 0) {
		(*filerow)--;
		*sub = lineCount(*filerow) - 1;
	} else {
		return 0;
	}
	return 1;
}

static int wrapForward(int *filerow, int *sub) {
	int start, end;
	if (wrapLine(*filerow, *sub, &start, &end)) {
		(*sub)++;
	} else if (*filerow < E.numrows) {
		(*filerow)++;
		*sub = 0;
	} else {
		return 0;
	}
	return 1;
}

/* Byte offset for column x of a screen line. */
static int wrapCx(int filerow, int sub, int x) {
	if (filerow >= E.numrows) return 0;

	erow *row = &E.row[filerow];
	int start, end;
	int more = wrapLine(filerow, sub, &start, &end);
	int rx = start + (x > 0 ? x : 0);
	if (more && rx >= end) rx = end - 1;

	int cx = editorRowRxToCx(row, rx);
	/* a tab can begin on the line above */
	if (cx < row->size && editorRowCxToRx(row, cx) < start)
		cx += utf8CharLen(&row->chars[cx], row->size - cx);
	return cx;
}

static int cursorRx(void) {
	return E.cy < E.numrows ? editorRowCxToRx(&E.row[E.cy], E.cx) : 0;
}

/* Scrolls so that the cursor's screen line is in the window. */
void wrapScroll(void) {
	int sub = wrapFind(E.cy, cursorRx());

	E.coloff = 0;
	if (E.rowoff < E.numrows) {
		int n = lineCount(E.rowoff);
		if (E.rowsub >= n) E.rowsub = n - 1;
	} else {
		E.rowsub = 0;
	}

	if (E.cy < E.rowoff || (E.cy == E.rowoff && sub < E.rowsub)) {
		E.rowoff = E.cy;
		E.rowsub = sub;
		return;
	}

	int top = E.cy, topsub = sub;
	for (int i = 1; i < E.screenrows; i++)
		if (!wrapBack(&top, &topsub)) break;
	if (E.rowoff < top || (E.rowoff == top && E.rowsub < topsub)) {
		E.rowoff = top;
		E.rowsub = topsub;
	}
}

/* Where the cursor sits in the window, which must already be scrolled. */
void editorCursorPos(int *y, int *x) {
	if (!E.wrap) {
		*y = E.cy - E.rowoff;
		*x = E.rx - E.coloff;
		return;
	}

	int sub = wrapFind(E.cy, E.rx);
	int row = E.rowoff, s = E.rowsub, start, end;
	for (*y = 0; *y < E.screenrows - 1 && (row != E.cy || s != sub); (*y)++)
		if (!wrapForward(&row, &s)) break;
	wrapLine(E.cy, sub, &start, &end);
	*x = E.rx - start;
	if (*x >= E.screencols) *x = E.screencols - 1;
}

/* Up and Down by screen line. */
void wrapMove(int dir) {
	int rx = cursorRx();
	int filerow = E.cy, sub = wrapFind(E.cy, rx), start, end;
	wrapLine(filerow, sub, &start, &end);
	if (E.wantrx < 0) E.wantrx = rx - start;

	if (dir < 0 ? wrapBack(&filerow, &sub) : wrapForward(&filerow, &sub)) {
		E.cy = filerow;
		E.cx = wrapCx(filerow, sub, E.wantrx);
	}
}

/* Places the cursor at column x of the y-th screen line of the window. */
void wrapClick(int x, int y) {
	int filerow = E.rowoff, sub = E.rowsub;
	if (y < 0) wrapBack(&filerow, &sub);
	while (y-- > 0)
		if (!wrapForward(&filerow, &sub)) break;
	E.cy = filerow;
	E.cx = wrapCx(filerow, sub, x);
}

void wrapScrollBy(int lines) {
	int step = lines < 0 ? -1 : 1;
	for (int i = 0; i != lines; i += step) {
		int row = E.rowoff, sub = E.rowsub;
		if (!(step < 0 ? wrapBack(&row, &sub) : wrapForward(&row, &sub))) break;
		if (row >= E.numrows) break;
		E.rowoff = row;
		E.rowsub = sub;
	}

	/* keep the cursor on screen */
	int rx = cursorRx();
	int sub = wrapFind(E.cy, rx), start, end;
	wrapLine(E.cy, sub, &start, &end);

	int last = E.rowoff, lastsub = E.rowsub;
	for (int i = 1; i < E.screenrows; i++)
		if (!wrapForward(&last, &lastsub)) break;

	if (E.cy < E.rowoff || (E.cy == E.rowoff && sub < E.rowsub)) {
		E.cy = E.rowoff;
		E.cx = wrapCx(E.rowoff, E.rowsub, rx - start);
	} else if (E.cy > last || (E.cy == last && sub > lastsub)) {
		E.cy = last;
		E.cx = wrapCx(last, lastsub, rx - start);
	}
}

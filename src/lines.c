#include "flint.h"

/* Jumps to a line typed as "12" or "12:5", near the middle of the window. */
void editorGoToLine(void) {
	char *text = editorPrompt("Go to line: %s", HELP_PROMPT, NULL);
	if (!text) return;

	char *end;
	long line = strtol(text, &end, 10);
	long col = *end == ':' ? strtol(end + 1, NULL, 10) : 1;
	if (end == text) {
		editorSetStatusMessage("Not a line number: %.40s", text);
		free(text);
		return;
	}
	free(text);

	selectionClear();
	if (line > E.numrows) line = E.numrows;
	E.cy = line > 1 ? line - 1 : 0;
	E.cx = 0;
	if (E.cy < E.numrows) {
		erow *row = &E.row[E.cy];
		while (col-- > 1 && E.cx < row->size)
			E.cx += utf8CharLen(&row->chars[E.cx], row->size - E.cx);
	}
	E.rowoff = E.cy > E.screenrows / 2 ? E.cy - E.screenrows / 2 : 0;
	E.rowsub = 0;
}

static int indentOf(const erow *row) {
	int i = 0;
	while (i < row->size && (row->chars[i] == ' ' || row->chars[i] == '\t')) i++;
	return i;
}

static int startsAt(const erow *row, int at, const char *mark) {
	int n = strlen(mark);
	if (at < 0 || at + n > row->size) return 0;
	if (E.syntax->flags & HL_NOCASE)
		return !strncasecmp(row->chars + at, mark, n);
	return !memcmp(row->chars + at, mark, n);
}

static void replaceAt(int y, int at, int dellen, const char *s) {
	int len = strlen(s);
	editorRowSplice(&E.row[y], at, dellen, s, len);
	selectionShift(y, at, len - dellen);
}

/* Comments out the current or selected lines, or uncomments them when every
 * one is already a comment. Blank lines are left alone. */
void editorToggleComment(void) {
	const char *open = E.syntax ? E.syntax->singleline_comment_start : NULL;
	const char *close = "";
	if (!open && E.syntax && E.syntax->multiline_comment_start) {
		open = E.syntax->multiline_comment_start;
		close = E.syntax->multiline_comment_end;
	}
	if (!open) {
		editorSetStatusMessage("No comment marker for this file type");
		return;
	}
	int openlen = strlen(open), closelen = strlen(close);

	int sy, ey;
	selectionLines(&sy, &ey);

	int column = -1, commented = 1;
	for (int y = sy; y <= ey; y++) {
		erow *row = &E.row[y];
		int at = indentOf(row);
		if (at == row->size) continue;
		if (column < 0 || at < column) column = at;
		if (!startsAt(row, at, open) ||
				(closelen && (row->size - at < openlen + closelen ||
							  !startsAt(row, row->size - closelen, close))))
			commented = 0;
	}
	if (column < 0) return;

	char before[32], after[32];
	snprintf(before, sizeof(before), "%s ", open);
	snprintf(after, sizeof(after), " %s", close);

	undoGroupBegin();
	for (int y = sy; y <= ey; y++) {
		erow *row = &E.row[y];
		int at = indentOf(row);
		if (at == row->size) continue;
		if (commented) {
			if (closelen) {
				int from = row->size - closelen;
				if (from > at + openlen && row->chars[from - 1] == ' ') from--;
				replaceAt(y, from, row->size - from, "");
			}
			int n = openlen;
			if (at + n < row->size && row->chars[at + n] == ' ') n++;
			replaceAt(y, at, n, "");
		} else {
			if (closelen) replaceAt(y, row->size, 0, after);
			replaceAt(y, column, 0, before);
		}
	}
	undoGroupEnd();
}

/* Moves the current or selected lines up (-1) or down (1) by one. */
void editorMoveLines(int dir) {
	if (E.cy >= E.numrows && !selectionActive()) return;
	int sy, ey;
	selectionLines(&sy, &ey);
	if (dir < 0 ? sy == 0 : ey >= E.numrows - 1) return;

	/* the line on the far side of the block hops over it */
	int from = dir < 0 ? sy - 1 : ey + 1;
	int len = E.row[from].size;
	char *text = malloc(len + 1);
	if (!text) die("malloc");
	memcpy(text, E.row[from].chars, len);

	undoGroupBegin();
	editorDelRow(from);
	editorInsertRow(dir < 0 ? ey : sy, text, len);
	selectionMoveRows(dir);
	undoGroupEnd();
	free(text);
}

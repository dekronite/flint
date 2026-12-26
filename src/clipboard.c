#include "flint.h"

static char *clip;
static int cliplen;
static int linewise;

static void clipSet(char *text, int len, int lines) {
	free(clip);
	clip = text;
	cliplen = len;
	linewise = lines;
}

void textInsert(const char *s, int len) {
	if (E.cy == E.numrows) editorInsertRow(E.numrows, "", 0);

	const char *nl = memchr(s, '\n', len);
	if (!nl) {
		editorRowSplice(&E.row[E.cy], E.cx, 0, s, len);
		E.cx += len;
		return;
	}

	int taillen = E.row[E.cy].size - E.cx;
	char *tail = malloc(taillen + 1);
	if (!tail) return;
	memcpy(tail, E.row[E.cy].chars + E.cx, taillen);
	editorRowSplice(&E.row[E.cy], E.cx, taillen, s, nl - s);

	const char *end = s + len;
	const char *p = nl + 1;
	while ((nl = memchr(p, '\n', end - p))) {
		editorInsertRow(++E.cy, (char *)p, nl - p);
		p = nl + 1;
	}
	editorInsertRow(++E.cy, (char *)p, end - p);
	E.cx = end - p;
	editorRowSplice(&E.row[E.cy], E.cx, 0, tail, taillen);
	free(tail);
}

static void copyLine(void) {
	if (E.cy >= E.numrows) return;
	erow *row = &E.row[E.cy];
	char *text = malloc(row->size + 1);
	if (!text) return;
	memcpy(text, row->chars, row->size);
	text[row->size] = '\n';
	clipSet(text, row->size + 1, 1);
}

static int copySelection(void) {
	int len;
	char *text = selectionText(&len);
	if (!text) return 0;
	clipSet(text, len, 0);
	return 1;
}

void editorCopy(void) {
	if (copySelection()) {
		editorSetStatusMessage("Copied selection");
		return;
	}
	copyLine();
	editorSetStatusMessage("Copied line");
}

void editorCut(void) {
	if (copySelection()) {
		undoBegin(UNDO_OTHER);
		selectionDelete();
		undoEnd();
		editorSetStatusMessage("Cut selection");
		return;
	}
	if (E.cy >= E.numrows) return;
	copyLine();
	int rx = editorRowCxToRx(&E.row[E.cy], E.cx);
	undoBegin(UNDO_OTHER);
	editorDelRow(E.cy);
	E.cx = E.cy < E.numrows ? editorRowRxToCx(&E.row[E.cy], rx) : 0;
	undoEnd();
	editorSetStatusMessage("Cut line");
}

void editorPaste(void) {
	if (!clip) {
		editorSetStatusMessage("Clipboard is empty");
		return;
	}
	int replacing = selectionActive();
	undoGroupBegin();
	if (replacing) selectionDelete();
	if (linewise && !replacing) {
		const char *p = clip, *end = clip + cliplen, *nl;
		while ((nl = memchr(p, '\n', end - p))) {
			editorInsertRow(E.cy++, (char *)p, nl - p);
			p = nl + 1;
		}
	} else {
		textInsert(clip, cliplen);
	}
	undoGroupEnd();
}

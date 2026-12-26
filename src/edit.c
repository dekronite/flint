#include "flint.h"

void editorInsertChar(int c) {
	undoBegin(c == ' ' || c == '\t' ? UNDO_SPACE : UNDO_TYPE);
	if (E.cy == E.numrows) {
		editorInsertRow(E.numrows, "", 0);
	}
	char ch = c;
	editorRowSplice(&E.row[E.cy], E.cx, 0, &ch, 1);
	E.cx++;
	undoEnd();
}

void editorInsertNewline(void) {
	undoBegin(UNDO_OTHER);
	if (E.cx == 0) {
		editorInsertRow(E.cy, "", 0);
	} else {
		erow *row = &E.row[E.cy];
		editorInsertRow(E.cy + 1, &row->chars[E.cx], row->size - E.cx);
		row = &E.row[E.cy];
		editorRowSplice(row, E.cx, row->size - E.cx, "", 0);
	}
	E.cy++;
	E.cx = 0;
	undoEnd();
}

void editorDelChar(void) {
	if (E.cy == E.numrows) return;
	if (E.cx == 0 && E.cy == 0) return;

	erow *row = &E.row[E.cy];
	if (E.cx > 0) {
		undoBegin(UNDO_BACK);
		int start = editorRowPrevCx(row, E.cx);
		while (E.cx > start) {
			editorRowSplice(row, E.cx - 1, 1, "", 0);
			E.cx--;
		}
	} else {
		undoBegin(UNDO_OTHER);
		E.cx = E.row[E.cy - 1].size;
		editorRowSplice(&E.row[E.cy - 1], E.cx, 0, row->chars, row->size);
		editorDelRow(E.cy);
		E.cy--;
	}
	undoEnd();
}

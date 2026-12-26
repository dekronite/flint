#include "flint.h"

static int isBlank(char c) {
	return c == ' ' || c == '\t';
}

static int leading(const erow *row) {
	int n = 0;
	while (n < row->size && isBlank(row->chars[n])) n++;
	return n;
}

static int indents(int how) {
	return E.syntax && (E.syntax->indent & how);
}

const char *indentUnit(void) {
	static const char spaces[] = "        ";
	int tabs = 0, spaced = 0, width = 0;
	for (int y = 0; y < E.numrows && y < 2000; y++) {
		erow *row = &E.row[y];
		if (row->size && row->chars[0] == '\t') {
			tabs++;
			continue;
		}
		int n = leading(row);
		if (n < 2 || n == row->size) continue;
		spaced++;
		if (!width || n < width) width = n;
	}
	if (!spaced && !tabs && E.syntax && E.syntax->unit) return E.syntax->unit;
	if (spaced <= tabs) return "\t";
	if (width > 8) width = 8;
	return spaces + 8 - width;
}

static char lastCode(erow *row, int cx) {
	for (int i = cx - 1; i >= 0; i--) {
		if (isBlank(row->chars[i])) continue;
		int r = editorRowCxToRidx(row, i);
		if (row->hl[r] == HL_COMMENT || row->hl[r] == HL_MLCOMMENT) continue;
		return bracketIsCode(row, r) ? row->chars[i] : 0;
	}
	return 0;
}

void editorNewlineIndent(void) {
	if (E.cy >= E.numrows || E.cx == 0) {
		editorInsertNewline();
		return;
	}

	erow *row = &E.row[E.cy];
	int lead = leading(row);
	if (lead > E.cx) lead = E.cx;
	char *indent = malloc(lead + 1);
	if (!indent) return;
	memcpy(indent, row->chars, lead);

	char last = lastCode(row, E.cx);
	char close = 0;
	if (indents(INDENT_BRACES))
		close = last == '{' ? '}' : last == '(' ? ')' : last == '[' ? ']' : 0;
	int deeper = close || (last == ':' && indents(INDENT_COLON));

	undoGroupBegin();
	int end = E.cx;
	while (end < row->size && isBlank(row->chars[end])) end++;
	if (end > E.cx) editorRowSplice(row, E.cx, end - E.cx, "", 0);
	int split = close && E.cx < row->size && row->chars[E.cx] == close;

	editorInsertNewline();
	if (lead) textInsert(indent, lead);
	if (deeper) {
		const char *unit = indentUnit();
		textInsert(unit, strlen(unit));
	}
	if (split) {
		int cx = E.cx, cy = E.cy;
		editorInsertNewline();
		if (lead) textInsert(indent, lead);
		E.cx = cx;
		E.cy = cy;
	}
	undoGroupEnd();
	free(indent);
}

static int shouldDedent(void) {
	if (!indents(INDENT_BRACES) || E.cy >= E.numrows || E.cx == 0) return 0;
	if (E.cy > 0 && E.row[E.cy - 1].hl_open_comment) return 0;
	for (int i = 0; i < E.cx; i++)
		if (!isBlank(E.row[E.cy].chars[i])) return 0;
	return 1;
}

void editorTypeChar(int c) {
	if (c != '}' || !shouldDedent()) {
		editorInsertChar(c);
		return;
	}

	int my, mr, len = 0;
	const char *indent = "";
	if (bracketScan(E.cy, editorRowCxToRidx(&E.row[E.cy], E.cx), -1, '}', '{', &my, &mr)) {
		indent = E.row[my].chars;
		len = leading(&E.row[my]);
	} else {
		int unit = strlen(indentUnit());
		len = E.cx > unit ? E.cx - unit : 0;
		indent = E.row[E.cy].chars;
	}

	char *copy = malloc(len + 1);
	if (!copy) return;
	memcpy(copy, indent, len);

	undoGroupBegin();
	editorRowSplice(&E.row[E.cy], 0, E.cx, copy, len);
	E.cx = len;
	editorInsertChar(c);
	undoGroupEnd();
	free(copy);
}

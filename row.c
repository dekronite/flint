#include "flint.h"

int utf8CharLen(const char *s, int avail) {
	unsigned char b = s[0];
	int n = 1;
	if (b >= 0xC2 && b <= 0xDF) n = 2;
	else if (b >= 0xE0 && b <= 0xEF) n = 3;
	else if (b >= 0xF0 && b <= 0xF4) n = 4;
	if (n > avail) return 1;
	for (int k = 1; k < n; k++)
		if (!UTF8_CONT(s[k])) return 1;
	return n;
}

int utf8CharWidth(const char *s, int len) {
	if (len == 1) return 1;
	unsigned char b = s[0];
	int cp;
	if (len == 2) cp = ((b & 0x1F) << 6) | (s[1] & 0x3F);
	else if (len == 3) cp = ((b & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
	else cp = ((b & 0x07) << 18) | ((s[1] & 0x3F) << 12) | ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);

	if ((cp >= 0x0300 && cp <= 0x036F) || (cp >= 0x200B && cp <= 0x200F) ||
			(cp >= 0xFE00 && cp <= 0xFE0F))
		return 0;
	if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) ||
			(cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
			(cp >= 0xFE30 && cp <= 0xFE6F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
			(cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F300 && cp <= 0x1F64F) ||
			(cp >= 0x1F680 && cp <= 0x1F6FF) || (cp >= 0x1F900 && cp <= 0x1F9FF) ||
			(cp >= 0x20000 && cp <= 0x3FFFD))
		return 2;
	return 1;
}

int editorRowCxToRx(erow *row, int cx) {
	int rx = 0;
	int j = 0;
	while (j < cx && j < row->size) {
		if (row->chars[j] == '\t') {
			rx += (FLINT_TAB_STOP - 1) - (rx % FLINT_TAB_STOP);
			rx++;
			j++;
		} else {
			int len = utf8CharLen(&row->chars[j], row->size - j);
			rx += utf8CharWidth(&row->chars[j], len);
			j += len;
		}
	}
	return rx;
}

int editorRowRxToCx(erow *row, int rx) {
	int cur_rx = 0;
	int cx = 0;
	while (cx < row->size) {
		int start = cx;
		if (row->chars[cx] == '\t') {
			cur_rx += (FLINT_TAB_STOP - 1) - (cur_rx % FLINT_TAB_STOP);
			cur_rx++;
			cx++;
		} else {
			int len = utf8CharLen(&row->chars[cx], row->size - cx);
			cur_rx += utf8CharWidth(&row->chars[cx], len);
			cx += len;
		}
		if (cur_rx > rx) return start;
	}
	return cx;
}

int editorRowCxToRidx(erow *row, int cx) {
	int idx = 0, col = 0, j = 0;
	while (j < cx && j < row->size) {
		if (row->chars[j] == '\t') {
			int n = FLINT_TAB_STOP - (col % FLINT_TAB_STOP);
			idx += n;
			col += n;
			j++;
		} else {
			int len = utf8CharLen(&row->chars[j], row->size - j);
			idx += len;
			col += utf8CharWidth(&row->chars[j], len);
			j += len;
		}
	}
	return idx;
}

int editorRowRidxToRx(erow *row, int ridx) {
	int col = 0, j = 0;
	while (j < ridx && j < row->rsize) {
		int len = utf8CharLen(&row->render[j], row->rsize - j);
		col += utf8CharWidth(&row->render[j], len);
		j += len;
	}
	return col;
}

int editorRowPrevCx(erow *row, int cx) {
	for (int k = 4; k >= 1; k--) {
		int s = cx - k;
		if (s >= 0 && utf8CharLen(&row->chars[s], row->size - s) == k) return s;
	}
	return cx > 0 ? cx - 1 : 0;
}

void editorUpdateRow(erow *row) {
	int tabs = 0;
	int j;
	for (j = 0; j < row->size; j++)
		if (row->chars[j] == '\t') tabs++;

	free(row->render);
	row->render = malloc(row->size + tabs*(FLINT_TAB_STOP - 1) + 1);

	int idx = 0, col = 0;
	for (j = 0; j < row->size; ) {
		if (row->chars[j] == '\t') {
			row->render[idx++] = ' ';
			col++;
			while (col % FLINT_TAB_STOP != 0) {
				row->render[idx++] = ' ';
				col++;
			}
			j++;
		} else {
			int len = utf8CharLen(&row->chars[j], row->size - j);
			memcpy(&row->render[idx], &row->chars[j], len);
			idx += len;
			col += utf8CharWidth(&row->chars[j], len);
			j += len;
		}
	}
	row->render[idx] = '\0';
	row->rsize = idx;

	editorUpdateSyntax(row);
}

void editorInsertRow(int at, char *s, size_t len) {
	if (at < 0 || at > E.numrows) return;

	if ((E.numrows & (E.numrows - 1)) == 0) {
		int cap = E.numrows ? E.numrows * 2 : 1;
		E.row = realloc(E.row, sizeof(erow) * cap);
		if (E.row == NULL) die("realloc");
	}
	memmove(&E.row[at + 1], &E.row[at], sizeof(erow) * (E.numrows - at));
	for (int j = at + 1; j <= E.numrows; j++) E.row[j].idx++;

	E.row[at].idx = at;

	E.row[at].size = len;
	E.row[at].chars = malloc(len + 1);
	memcpy(E.row[at].chars, s, len);
	E.row[at].chars[len] = '\0';

	E.row[at].rsize = 0;
	E.row[at].render = NULL;
	E.row[at].hl = NULL;
	E.row[at].hl_open_comment = 0;
	editorUpdateRow(&E.row[at]);

	E.numrows++;
	E.dirty++;
	undoRecordInsRow(at, s, len);
}

void editorFreeRow(erow *row) {
	free(row->render);
	free(row->chars);
	free(row->hl);
}

void editorDelRow(int at) {
	if (at < 0 || at >= E.numrows) return;
	undoRecordDelRow(at, E.row[at].chars, E.row[at].size);
	editorFreeRow(&E.row[at]);
	memmove(&E.row[at], &E.row[at + 1], sizeof(erow) * (E.numrows - at - 1));
	for (int j = at; j < E.numrows - 1; j++) E.row[j].idx--;
	E.numrows--;
	E.dirty++;
}

void editorRowSplice(erow *row, int at, int dellen, const char *s, int slen) {
	if (at < 0) at = 0;
	if (at > row->size) at = row->size;
	if (dellen < 0) dellen = 0;
	if (dellen > row->size - at) dellen = row->size - at;

	int newsize = row->size - dellen + slen;
	if (newsize > row->size) {
		char *p = realloc(row->chars, newsize + 1);
		if (!p) return;
		row->chars = p;
	}
	undoRecordSplice(row->idx, at, row->chars + at, dellen, s, slen);
	memmove(row->chars + at + slen, row->chars + at + dellen,
			row->size - at - dellen + 1);
	memcpy(row->chars + at, s, slen);
	row->size = newsize;
	editorUpdateRow(row);
	E.dirty++;
}

void editorRowInsertChar(erow *row, int at, int c) {
	char ch = c;
	editorRowSplice(row, at, 0, &ch, 1);
}

void editorRowAppendString(erow *row, char *s, size_t len) {
	editorRowSplice(row, row->size, 0, s, len);
}

void editorRowDelChar(erow *row, int at) {
	if (at < 0 || at >= row->size) return;
	editorRowSplice(row, at, 1, "", 0);
}

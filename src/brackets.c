#include "flint.h"

#define SCAN_ROWS 10000

static struct {
	int y, r;
	unsigned char hl;
} marks[2];
static int nmarks;

int bracketIsCode(erow *row, int r) {
	unsigned char h = row->hl[r];
	return h != HL_COMMENT && h != HL_MLCOMMENT && h != HL_STRING &&
		   h != HL_KEY;
}

int bracketScan(int y, int r, int dir, char self, char other, int *my, int *mr) {
	int depth = 0;
	for (int n = 0; n < SCAN_ROWS && y >= 0 && y < E.numrows; n++, y += dir) {
		erow *row = &E.row[y];
		if (n) r = dir > 0 ? -1 : row->rsize;
		for (r += dir; r >= 0 && r < row->rsize; r += dir) {
			char ch = row->render[r];
			if ((ch != self && ch != other) || !bracketIsCode(row, r)) continue;
			if (ch == self) {
				depth++;
			} else if (depth == 0) {
				*my = y;
				*mr = r;
				return 1;
			} else {
				depth--;
			}
		}
	}
	return 0;
}

static void mark(int y, int r) {
	marks[nmarks].y = y;
	marks[nmarks].r = r;
	marks[nmarks].hl = E.row[y].hl[r];
	E.row[y].hl[r] = HL_MATCH;
	nmarks++;
}

void bracketsMark(void) {
	static const char open[] = "([{", close[] = ")]}";
	nmarks = 0;
	if (E.cy >= E.numrows || E.image.active) return;

	erow *row = &E.row[E.cy];
	for (int cx = E.cx; cx >= 0 && cx >= E.cx - 1; cx--) {
		if (cx >= row->size) continue;
		char ch = row->chars[cx];
		if (!ch) continue;
		const char *o = strchr(open, ch), *c = strchr(close, ch);
		if (!o && !c) continue;
		int r = editorRowCxToRidx(row, cx);
		if (!bracketIsCode(row, r)) continue;

		int my, mr;
		int dir = o ? 1 : -1;
		char other = o ? close[o - open] : open[c - close];
		if (bracketScan(E.cy, r, dir, ch, other, &my, &mr)) {
			mark(E.cy, r);
			mark(my, mr);
		}
		return;
	}
}

void bracketsRestore(void) {
	while (nmarks > 0) {
		nmarks--;
		E.row[marks[nmarks].y].hl[marks[nmarks].r] = marks[nmarks].hl;
	}
}

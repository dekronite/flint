#include "flint.h"

#define SCAN_ROWS 10000

int bracketIsCode(erow *row, int r) {
	unsigned char h = row->hl[r];
	return h != HL_COMMENT && h != HL_MLCOMMENT && h != HL_STRING;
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

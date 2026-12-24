#include "flint.h"

static int origin_cx, origin_cy;

static int matchIn(erow *row, const char *query, int lo, int hi, int dir) {
	int found = -1;
	char *m = row->render;
	while ((m = strstr(m, query))) {
		int at = m - row->render;
		if (at >= hi) break;
		if (at >= lo) {
			found = at;
			if (dir > 0) break;
		}
		m++;
	}
	return found;
}

static void editorFindCallback(char *query, int key) {
	static int last_row = -1;
	static int last_at;

	static int saved_hl_line;
	static char *saved_hl = NULL;

	if (saved_hl) {
		memcpy(E.row[saved_hl_line].hl, saved_hl, E.row[saved_hl_line].rsize);
		free(saved_hl);
		saved_hl = NULL;
	}

	int dir = 1, again = 0;
	if (key == '\r' || key == '\x1b') {
		last_row = -1;
		return;
	} else if (key == ARROW_RIGHT || key == ARROW_DOWN) {
		again = 1;
	} else if (key == ARROW_LEFT || key == ARROW_UP) {
		again = 1;
		dir = -1;
	} else {
		last_row = -1;
	}

	if (query[0] == '\0' || E.numrows == 0) {
		last_row = -1;
		return;
	}

	int y, from;
	if (again && last_row >= 0) {
		y = last_row;
		from = dir > 0 ? last_at + 1 : last_at;
	} else if (origin_cy < E.numrows) {
		y = origin_cy;
		from = editorRowCxToRidx(&E.row[y], origin_cx);
	} else {
		y = 0;
		from = 0;
	}

	for (int i = 0; i <= E.numrows; i++) {
		int current = ((y + dir * i) % E.numrows + E.numrows) % E.numrows;
		erow *row = &E.row[current];
		int lo = 0, hi = row->rsize;
		if (i == 0) {
			if (dir > 0) lo = from;
			else hi = from;
		} else if (i == E.numrows) {
			if (dir > 0) hi = from;
			else lo = from;
		}
		int at = matchIn(row, query, lo, hi, dir);
		if (at < 0) continue;

		last_row = current;
		last_at = at;
		E.cy = current;
		E.cx = editorRowRxToCx(row, editorRowRidxToRx(row, at));
		E.rowoff = E.numrows;

		saved_hl_line = current;
		saved_hl = malloc(row->rsize + 1);
		memcpy(saved_hl, row->hl, row->rsize);
		memset(&row->hl[at], HL_MATCH, strlen(query));
		break;
	}
}

void editorFind(void) {
	int saved_cx = E.cx;
	int saved_cy = E.cy;
	int saved_coloff = E.coloff;
	int saved_rowoff = E.rowoff;
	origin_cx = E.cx;
	origin_cy = E.cy;

	char *query = editorPrompt("Search: %s", HELP_FIND, editorFindCallback);

	if (query) {
		free(query);
	} else {
		E.cx = saved_cx;
		E.cy = saved_cy;
		E.coloff = saved_coloff;
		E.rowoff = saved_rowoff;
	}
}

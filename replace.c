#include "flint.h"

static void rowReplace(erow *row, int at, int len, const char *s, int slen) {
	int newsize = row->size - len + slen;
	char *buf = malloc(newsize + 1);
	if (!buf) return;
	memcpy(buf, row->chars, at);
	memcpy(buf + at, s, slen);
	memcpy(buf + at + slen, row->chars + at + len, row->size - at - len);
	buf[newsize] = '\0';
	free(row->chars);
	row->chars = buf;
	row->size = newsize;
	editorUpdateRow(row);
	E.dirty++;
}

static void showMatch(erow *row, int cx, int len) {
	E.cy = row->idx;
	E.cx = cx;
	int rs = editorRowCxToRidx(row, cx);
	int re = editorRowCxToRidx(row, cx + len);
	memset(&row->hl[rs], HL_MATCH, re - rs);
}

static int askReplace(void) {
	for (;;) {
		int c = editorReadKey();
		switch (c) {
			case 'y': case 'Y': case '\r': return 'y';
			case 'n': case 'N': return 'n';
			case 'a': case 'A': return 'a';
			case '\x1b': return 'q';
		}
	}
}

void editorReplace(void) {
	char *find = editorPrompt("Replace: %s", HELP_PROMPT, NULL);
	if (!find) return;
	char *with = editorPrompt("Replace with: %s", HELP_REPLACE_WITH, NULL);
	if (!with) {
		free(find);
		editorSetStatusMessage("Replace cancelled");
		return;
	}

	int flen = strlen(find), wlen = strlen(with);
	int saved_cx = E.cx, saved_cy = E.cy;
	int count = 0, all = 0, stop = 0;

	for (int y = 0; y < E.numrows && !stop; y++) {
		int from = 0;
		char *m;
		while (!stop && (m = strstr(E.row[y].chars + from, find))) {
			int at = m - E.row[y].chars;
			int doit = all;
			if (!all) {
				showMatch(&E.row[y], at, flen);
				E.help_ctx = HELP_REPLACE_ASK;
				editorSetStatusMessage("Replace this match?");
				editorRefreshScreen();
				int key = askReplace();
				editorUpdateRow(&E.row[y]);
				if (key == 'y') doit = 1;
				else if (key == 'a') doit = all = 1;
				else if (key == 'q') stop = 1;
			}
			if (stop) break;
			if (doit) {
				rowReplace(&E.row[y], at, flen, with, wlen);
				count++;
				from = at + wlen;
			} else {
				from = at + flen;
			}
			E.cy = y;
			E.cx = from;
		}
	}

	E.help_ctx = HELP_EDITOR;
	if (count == 0) {
		E.cx = saved_cx;
		E.cy = saved_cy;
	}
	editorSetStatusMessage(count ? "Replaced %d occurrence%s" : "No replacements made",
						   count, count == 1 ? "" : "s");
	free(find);
	free(with);
}

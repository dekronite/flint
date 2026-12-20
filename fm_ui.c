#include "flint.h"

/* Appends at most maxcols columns of s (UTF-8 aware, control bytes shown
 * as '?') and returns how many columns were used. */
static int fmPutText(struct abuf *ab, const char *s, int maxcols) {
	int cols = 0;
	const char *p = s;
	while (*p && cols < maxcols) {
		unsigned char ch = *p;
		int n = 1;
		if (ch < 32 || ch == 127 || (ch >= 0x80 && ch < 0xC0)) {
			abAppend(ab, "?", 1);
			p++;
			cols++;
			continue;
		}
		if (ch >= 0xF0) n = 4;
		else if (ch >= 0xE0) n = 3;
		else if (ch >= 0xC0) n = 2;
		for (int k = 1; k < n; k++) {
			if (((unsigned char)p[k] & 0xC0) != 0x80) {
				n = 1;
				break;
			}
		}
		abAppend(ab, p, n);
		p += n;
		cols++;
	}
	return cols;
}

static void fmPad(struct abuf *ab, int used, int width) {
	while (used++ < width) abAppend(ab, " ", 1);
}

/* Draws screen row y of the sidebar: exactly E.fm.width columns + border. */
void fmDrawRow(struct abuf *ab, int y) {
	int w = E.fm.width;
	int used = 0;

	if (y == 0) {
		int tcols = w - 9;
		abAppendStr(ab, "\x1b[7m");
		used = fmPutText(ab, " EXPLORER", tcols);
		fmPad(ab, used, tcols);
		abAppendStr(ab, "[-][+][x]");
		abAppendStr(ab, "\x1b[m");
	} else if (y == 1) {
		const char *root = E.fm.root ? E.fm.root : "";
		int rlen = strlen(root);
		abAppendStr(ab, "\x1b[2m");
		used += fmPutText(ab, " ", 1);
		if (rlen > w - 1) {
			used += fmPutText(ab, "..", 2);
			const char *tail = root + rlen - (w - 3);
			while (((unsigned char)*tail & 0xC0) == 0x80) tail++;
			used += fmPutText(ab, tail, w - used);
		} else {
			used += fmPutText(ab, root, w - used);
		}
		fmPad(ab, used, w);
		abAppendStr(ab, "\x1b[m");
	} else {
		int idx = E.fm.scroll + (y - FM_HEADER_ROWS);
		if (idx < E.fm.count) {
			struct fmEntry *e = &E.fm.entries[idx];
			int sel = (idx == E.fm.cursor);
			int cur = (!e->is_dir && E.abspath && !strcmp(e->path, E.abspath));

			if (sel) abAppendStr(ab, E.fm.focused ? "\x1b[7m" : "\x1b[100m");
			else if (e->is_dir) abAppendStr(ab, "\x1b[1;34m");
			else if (cur) abAppendStr(ab, "\x1b[1;33m");

			int indent = e->depth * 2;
			if (indent > w - 4) indent = w - 4;
			while (used < indent) {
				abAppend(ab, " ", 1);
				used++;
			}
			if (e->is_dir) used += fmPutText(ab, e->expanded ? "v " : "> ", 2);
			else used += fmPutText(ab, "  ", 2);
			used += fmPutText(ab, e->name, w - used);
			if (e->is_dir && used < w) used += fmPutText(ab, "/", 1);
			fmPad(ab, used, w);
			abAppendStr(ab, "\x1b[m");
		} else if (E.fm.count == 0 && y == FM_HEADER_ROWS) {
			abAppendStr(ab, "\x1b[2m");
			used = fmPutText(ab, " (empty)", w);
			fmPad(ab, used, w);
			abAppendStr(ab, "\x1b[m");
		} else {
			fmPad(ab, 0, w);
		}
	}

	abAppendStr(ab, E.fm.dragging ? "\x1b[47m \x1b[m" : "\x1b[100m \x1b[m");
}

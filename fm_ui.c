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

void fmProcessKey(int c) {
	if (c != '\r') {
		free(E.fm.pending);
		E.fm.pending = NULL;
	}

	int listrows = E.screenrows - FM_HEADER_ROWS;
	if (listrows < 1) listrows = 1;
	struct fmEntry *e = (E.fm.cursor < E.fm.count)
		? &E.fm.entries[E.fm.cursor] : NULL;

	switch (c) {
		case ARROW_UP:
			if (E.fm.cursor > 0) E.fm.cursor--;
			break;
		case ARROW_DOWN:
			if (E.fm.cursor < E.fm.count - 1) E.fm.cursor++;
			break;
		case PAGE_UP:
			E.fm.cursor -= listrows;
			break;
		case PAGE_DOWN:
			E.fm.cursor += listrows;
			break;
		case HOME_KEY:
			E.fm.cursor = 0;
			break;
		case END_KEY:
			E.fm.cursor = E.fm.count - 1;
			break;

		case ARROW_RIGHT:
			if (e && e->is_dir) {
				if (!e->expanded) fmExpand(E.fm.cursor);
				else if (E.fm.cursor + 1 < E.fm.count &&
						 E.fm.entries[E.fm.cursor + 1].depth > e->depth)
					E.fm.cursor++;
			}
			break;
		case ARROW_LEFT:
			if (!e) break;
			if (e->is_dir && e->expanded) {
				fmCollapse(E.fm.cursor);
			} else if (e->depth > 0) {
				for (int i = E.fm.cursor - 1; i >= 0; i--) {
					if (E.fm.entries[i].depth < e->depth) {
						E.fm.cursor = i;
						break;
					}
				}
			}
			break;

		case '\r':
			if (e) fmActivate(E.fm.cursor);
			break;

		case '+':
		case '=':
		case '>':
			fmResize(FM_RESIZE_STEP);
			break;
		case '-':
		case '_':
		case '<':
			fmResize(-FM_RESIZE_STEP);
			break;

		case 'h':
			E.fm.show_hidden = !E.fm.show_hidden;
			fmReload();
			editorSetStatusMessage("Hidden files: %s", E.fm.show_hidden ? "shown" : "hidden");
			break;
		case 'r':
			fmReload();
			editorSetStatusMessage("Explorer refreshed");
			break;
		case 'u':
		case BACKSPACE:
			fmGoParent();
			break;
		case 'c':
			if (e && e->is_dir) fmSetRoot(e->path);
			break;

		case '\x1b':
			E.fm.focused = 0;
			break;
	}

	fmEnsureVisible();
}

/* Mouse: click files/folders/buttons, drag the border to resize,
 * click in the text to place the cursor, wheel to scroll. */
void fmHandleMouse(void) {
	int x = E.mouse_x - 1;
	int y = E.mouse_y - 1;
	int btn = E.mouse_b & 3;
	int motion = E.mouse_b & 32;
	int wheel = E.mouse_b & 64;

	if (wheel) {
		if (btn > 1) return;
		int dir = (btn == 0) ? -1 : 1;
		if (E.fm.visible && x < E.fm.width) {
			E.fm.scroll += dir * 3;
			fmClampScroll();
		} else {
			E.rowoff += dir * 3;
			if (E.rowoff > E.numrows - 1) E.rowoff = E.numrows - 1;
			if (E.rowoff < 0) E.rowoff = 0;
			if (E.cy < E.rowoff) E.cy = E.rowoff;
			if (E.cy >= E.rowoff + E.screenrows)
				E.cy = E.rowoff + E.screenrows - 1;
			if (E.cy > E.numrows) E.cy = E.numrows;
			if (E.cy < 0) E.cy = 0;
			int rowlen = (E.cy < E.numrows) ? E.row[E.cy].size : 0;
			if (E.cx > rowlen) E.cx = rowlen;
		}
		return;
	}

	if (!E.mouse_press) {
		E.fm.dragging = 0;
		return;
	}
	if (E.fm.dragging) {
		if (motion) {
			E.fm.width = x;
			editorUpdateLayout();
		}
		return;
	}
	if (motion || btn != 0) return;
	if (y < 0 || y >= E.screenrows) return;

	if (E.fm.visible && x == E.fm.width) {
		E.fm.dragging = 1;
		return;
	}

	if (E.fm.visible && x < E.fm.width) {
		E.fm.focused = 1;
		if (y == 0) {
			int bx = x - (E.fm.width - 9);
			if (bx >= 0 && bx < 3) {
				fmResize(-FM_RESIZE_STEP * 2);
			} else if (bx >= 3 && bx < 6) {
				fmResize(FM_RESIZE_STEP * 2);
			} else if (bx >= 6 && bx < 9) {
				E.fm.visible = 0;
				E.fm.focused = 0;
				editorUpdateLayout();
			}
		} else if (y >= FM_HEADER_ROWS) {
			int idx = E.fm.scroll + (y - FM_HEADER_ROWS);
			if (idx < E.fm.count) {
				E.fm.cursor = idx;
				fmActivate(idx);
				fmEnsureVisible();
			}
		}
		return;
	}

	E.fm.focused = 0;
	if (x < E.xoff) return;
	int filerow = y + E.rowoff;
	if (filerow > E.numrows) filerow = E.numrows;
	E.cy = filerow;
	if (filerow < E.numrows) {
		int rx = x - E.xoff + E.coloff;
		if (rx < 0) rx = 0;
		E.cx = editorRowRxToCx(&E.row[filerow], rx);
	} else {
		E.cx = 0;
	}
}
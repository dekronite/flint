#include "flint.h"

static void fmPad(struct abuf *ab, int used, int width) {
	while (used++ < width) abAppend(ab, " ", 1);
}

static const char *fmIcon(const struct fmEntry *e) {
	if (!E.nerd) {
		if (!e->is_dir) return "  ";
		if (E.console) return e->expanded ? "- " : "+ ";
		return e->expanded ? "\xe2\x96\xbe " : "\xe2\x96\xb8 ";
	}
	if (e->is_dir) return e->expanded ? "\xef\x81\xbc " : "\xef\x81\xbb ";
	const char *dot = strrchr(e->name, '.');
	if (dot && (!strcmp(dot, ".c") || !strcmp(dot, ".h"))) return "\xee\x98\x9e ";
	if (dot && !strcmp(dot, ".md")) return "\xee\x98\x89 ";
	if (!strcasecmp(e->name, "makefile")) return "\xee\x9d\xb9 ";
	return "\xef\x85\x9b ";
}

static void fmDrawTitle(struct abuf *ab, int w) {
	int tcols = w - FM_BUTTONS_WIDTH;
	int caps = E.nerd ? 2 : 0;
	int text = tcols - caps - 2;
	int used = 0;

	if (text > 0) {
		if (E.nerd) abAppendStr(ab, "\x1b[38;5;110m\xee\x82\xb2");
		abAppendStr(ab, "\x1b[1;38;5;235;48;5;110m ");
		used = 2 + caps + abAppendText(ab, "EXPLORER", text);
		abAppendStr(ab, " ");
		if (E.nerd) abAppendStr(ab, "\x1b[22;38;5;110;49m\xee\x82\xb0");
		abAppendStr(ab, "\x1b[m");
	}
	fmPad(ab, used, tcols);
	abAppendStr(ab, "\x1b[38;5;245m - + x \x1b[m");
}

void fmDrawRow(struct abuf *ab, int y) {
	int w = E.fm.width;
	int used = 0;

	if (y == 0) {
		fmDrawTitle(ab, w);
	} else if (y == 1) {
		const char *root = E.fm.root ? E.fm.root : "";
		const char *slash = strrchr(root, '/');
		const char *name = slash && slash[1] ? slash + 1 : root;
		abAppendStr(ab, "\x1b[1;38;5;243m");
		used += abAppendText(ab, " ", 1);
		used += abAppendText(ab, name, w - used);
		fmPad(ab, used, w);
		abAppendStr(ab, "\x1b[m");
	} else {
		int idx = E.fm.scroll + (y - FM_HEADER_ROWS);
		if (idx < E.fm.count) {
			struct fmEntry *e = &E.fm.entries[idx];
			int sel = (idx == E.fm.cursor);
			int cur = (!e->is_dir && E.abspath && !strcmp(e->path, E.abspath));

			if (sel) abAppendStr(ab, E.fm.focused ? "\x1b[48;5;238m" : "\x1b[48;5;236m");
			if (sel && E.fm.focused) {
				abAppendStr(ab, "\x1b[38;5;110m");
				abAppendStr(ab, E.console ? ">" : "\xe2\x96\x8e");
			}
			else abAppendStr(ab, " ");
			used = 1;

			if (e->is_dir) abAppendStr(ab, "\x1b[1;38;5;110m");
			else if (cur) abAppendStr(ab, "\x1b[1;38;5;215m");
			else abAppendStr(ab, "\x1b[22;38;5;252m");

			int indent = e->depth * 2;
			if (indent > w - 6) indent = w - 6;
			while (used < indent + 1) {
				abAppend(ab, " ", 1);
				used++;
			}
			used += abAppendText(ab, fmIcon(e), 2);
			used += abAppendText(ab, e->name, w - used);
			fmPad(ab, used, w);
			abAppendStr(ab, "\x1b[m");
		} else if (E.fm.count == 0 && y == FM_HEADER_ROWS) {
			abAppendStr(ab, "\x1b[38;5;243m");
			used = abAppendText(ab, " (empty)", w);
			fmPad(ab, used, w);
			abAppendStr(ab, "\x1b[m");
		} else {
			fmPad(ab, 0, w);
		}
	}

	abAppendStr(ab, E.fm.dragging ? "\x1b[38;5;110m\xe2\x94\x82\x1b[m" : "\x1b[38;5;240m\xe2\x94\x82\x1b[m");
}

void fmProcessKey(int c) {
	int listrows = E.fm.rows - FM_HEADER_ROWS;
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

void fmHandleMouse(void) {
	if (selectionMouse()) return;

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
			winWheel(x, y, dir);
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
	if (y < 0) return;

	if (E.fm.visible && x <= E.fm.width && y >= E.fm.rows) return;

	if (E.fm.visible && x == E.fm.width) {
		E.fm.dragging = 1;
		return;
	}

	if (E.fm.visible && x < E.fm.width) {
		E.fm.focused = 1;
		if (y == 0) {
			/* each button is its sign and the space before it */
			int bx = x - (E.fm.width - FM_BUTTONS_WIDTH);
			if (bx >= 0 && bx < 2) {
				fmResize(-FM_RESIZE_STEP * 2);
			} else if (bx >= 2 && bx < 4) {
				fmResize(FM_RESIZE_STEP * 2);
			} else if (bx >= 4) {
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
	if (tabsShown() && y == 0) tabsClick(x);
	else winClick(x, y);
}

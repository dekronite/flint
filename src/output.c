#include "flint.h"

void editorScroll(void) {
	E.rx = 0;
	if (E.cy < E.numrows) {
		E.rx = editorRowCxToRx(&E.row[E.cy], E.cx);
	}

	if (E.wrap) {
		wrapScroll();
		return;
	}
	E.rowsub = 0;

	if (E.cy < E.rowoff) {
		E.rowoff = E.cy;
	}
	if (E.cy >= E.rowoff + E.screenrows) {
		E.rowoff = E.cy - E.screenrows + 1;
	}
	if (E.rx < E.coloff) {
		E.coloff = E.rx;
	}
	if (E.rx >= E.coloff + E.screencols) {
		E.coloff = E.rx - E.screencols + 1;
	}
}

/* Draws the columns of a row from left up to limit and returns how many
 * were written. */
static int editorDrawRowText(struct abuf *ab, erow *row, int left, int limit) {
	int col = 0, j = 0, current_color = -1;
	int from = 0, to = 0, eol = 0, marked = 0;
	if (!E.unfocused) selectionSpan(row, &from, &to, &eol);

	while (j < row->rsize && col < limit) {
		int selected = j >= from && j < to;
		if (selected != marked) {
			abAppendStr(ab, selected ? "\x1b[48;5;24m" : "\x1b[49m");
			marked = selected;
		}

		int len = utf8CharLen(&row->render[j], row->rsize - j);
		int w = utf8CharWidth(&row->render[j], len);
		unsigned char ch = row->render[j];

		if (col + w <= left) {
			j += len;
			col += w;
			continue;
		}
		if (col < left || col + w > limit) {
			int visible = (col < left) ? col + w - left : limit - col;
			while (visible-- > 0) abAppend(ab, " ", 1);
			j += len;
			col += w;
			continue;
		}

		if (len == 1 && (ch < 32 || ch == 127 || ch >= 0x80)) {
			char sym = (ch <= 26) ? '@' + ch : '?';
			abAppend(ab, "\x1b[7m", 4);
			abAppend(ab, &sym, 1);
			abAppend(ab, "\x1b[m", 3);
			marked = 0;
			if (current_color != -1) {
				char buf[16];
				int clen = snprintf(buf, sizeof(buf), "\x1b[38;5;%dm", current_color);
				abAppend(ab, buf, clen);
			}
		} else if (row->hl[j] == HL_NORMAL) {
			if (current_color != -1) {
				abAppend(ab, "\x1b[39m", 5);
				current_color = -1;
			}
			abAppend(ab, &row->render[j], len);
		} else {
			int color = editorSyntaxToColor(row->hl[j]);
			if (color != current_color) {
				current_color = color;
				char buf[16];
				int clen = snprintf(buf, sizeof(buf), "\x1b[38;5;%dm", color);
				abAppend(ab, buf, clen);
			}
			abAppend(ab, &row->render[j], len);
		}
		j += len;
		col += w;
	}
	if (eol && col >= left && col < limit) {
		abAppendStr(ab, "\x1b[48;5;24m ");
		col++;
	}
	abAppendStr(ab, "\x1b[39;49m");
	if (col > limit) col = limit;
	return col > left ? col - left : 0;
}

static void editorDrawGutter(struct abuf *ab, int filerow) {
	if (!E.gutter) return;

	char buf[32] = "";
	int current = (filerow == E.cy);
	if (filerow < E.numrows || (current && E.numrows)) {
		int n = filerow + 1;
		if (E.linenum == LINES_RELATIVE && !current)
			n = abs(filerow - E.cy);
		snprintf(buf, sizeof(buf), "%*d ", E.gutter - 1, n);
	}
	abAppendStr(ab, current ? "\x1b[38;5;215m" : "\x1b[38;5;240m");
	if (buf[0]) abAppendStr(ab, buf);
	else abPad(ab, 0, E.gutter);
	abAppendStr(ab, "\x1b[39m");
}

void editorMoveTo(struct abuf *ab, int y, int x) {
	char buf[32];
	snprintf(buf, sizeof(buf), "\x1b[%d;%dH", y + 1, x + 1);
	abAppendStr(ab, buf);
}

static void editorDrawEmptyRow(struct abuf *ab, int y) {
	int used = 0;
	if (E.numrows == 0 && y == E.screenrows / 3) {
		char welcome[80];
		int welcomelen = snprintf(welcome, sizeof(welcome),
			"Flint editor -- version %s", FLINT_VERSION);
		if (welcomelen > E.screencols) welcomelen = E.screencols;
		int padding = (E.screencols - welcomelen) / 2;
		abAppendStr(ab, "\x1b[38;5;240m");
		if (padding) {
			abAppend(ab, "~", 1);
			used = 1;
		}
		abPad(ab, used, padding);
		abAppend(ab, welcome, welcomelen);
		used = (padding > used ? padding : used) + welcomelen;
	} else {
		abAppendStr(ab, "\x1b[38;5;240m~");
		used = 1;
	}
	abAppendStr(ab, "\x1b[39m");
	abPad(ab, used, E.screencols);
}

/* Draws the text area of the window in E. picture says whether this window
 * is the one showing its image. */
void editorDrawRows(struct abuf *ab, int picture) {
	int filerow = E.rowoff, sub = E.rowsub;

	for (int y = 0; y < E.screenrows; y++) {
		int edge = E.xoff - E.gutter;
		editorMoveTo(ab, E.yoff + y, edge);

		if (E.image.active) {
			if (picture && E.image.repaint) {
				abPad(ab, 0, E.screencols);
				editorMoveTo(ab, E.yoff + y, edge);
				imageDrawRow(ab, y);
			} else if (!picture) {
				int used = 0;
				if (y == E.screenrows / 2)
					used = abAppendText(ab, " Image: focus this window to view it",
										E.screencols);
				abPad(ab, used, E.screencols);
			}
			continue;
		}

		if (sub) abPad(ab, 0, E.gutter);
		else editorDrawGutter(ab, filerow);

		int left = E.coloff, limit = E.coloff + E.screencols;
		int more = 0;
		if (E.wrap) {
			more = wrapLine(filerow, sub, &left, &limit);
			/* the last screen line has room for a selected newline */
			if (!more || limit > left + E.screencols) limit = left + E.screencols;
		}

		if (filerow >= E.numrows) {
			editorDrawEmptyRow(ab, y);
		} else {
			int used = editorDrawRowText(ab, &E.row[filerow], left, limit);
			abPad(ab, used, E.screencols);
		}

		if (more) {
			sub++;
		} else {
			filerow++;
			sub = 0;
		}
	}
}

#define BAR_BG 236

static int pillWidth(int textcols) {
	return textcols + 2 + (E.nerd ? 2 : 0);
}

static int drawPill(struct abuf *ab, int bg, int fg, const char *text, int maxcols) {
	char buf[48];
	int w = 0;
	if (E.nerd) {
		snprintf(buf, sizeof(buf), "\x1b[38;5;%d;48;5;%dm\xee\x82\xb2", bg, BAR_BG);
		abAppendStr(ab, buf);
		w++;
	}
	snprintf(buf, sizeof(buf), "\x1b[1;38;5;%d;48;5;%dm ", fg, bg);
	abAppendStr(ab, buf);
	w += 2 + abAppendText(ab, text, maxcols);
	abAppendStr(ab, " ");
	if (E.nerd) {
		snprintf(buf, sizeof(buf), "\x1b[22;38;5;%d;48;5;%dm\xee\x82\xb0", bg, BAR_BG);
		abAppendStr(ab, buf);
		w++;
	}
	abAppendStr(ab, "\x1b[0;48;5;236m");
	return w;
}

void editorDrawStatusBar(struct abuf *ab) {
	int width = E.statusw;
	int wide = width >= 50;
	char ft[32] = "", pos[64] = "";
	int rightw = 0;

	if (E.image.active) {
		imageLabel(ft, sizeof(ft));
		if (wide) rightw = pillWidth(strlen(ft));
	} else if (wide) {
		int pct = E.numrows ? (E.cy + 1) * 100 / E.numrows : 100;
		if (pct > 100) pct = 100;
		snprintf(ft, sizeof(ft), "%s", E.syntax ? E.syntax->filetype : "text");
		snprintf(pos, sizeof(pos), "%d:%d  %d%%", E.cy + 1, E.rx + 1, pct);
		rightw = pillWidth(strlen(ft)) + 1 + pillWidth(strlen(pos));
	}

	int dirtyw = E.dirty ? 1 + pillWidth(1) : 0;
	int namemax = width - rightw - dirtyw - pillWidth(0) - 1;
	if (namemax < 1) namemax = 1;

	char name[PATH_MAX + 32];
	const char *file = E.filename ? E.filename : "[No Name]";
	if (bufCount() > 1)
		snprintf(name, sizeof(name), "%d/%d %s", bufCurrent() + 1, bufCount(), file);
	else
		snprintf(name, sizeof(name), "%s", file);

	abAppendStr(ab, "\x1b[0;48;5;236m");
	int used = drawPill(ab, E.unfocused ? 240 : 110, E.unfocused ? 252 : 235,
						name, namemax);
	if (E.dirty) {
		abAppend(ab, " ", 1);
		used += 1 + drawPill(ab, 215, 235,
							 E.console ? "*" : "\xe2\x97\x8f", 1);
	}
	while (used++ < width - rightw) abAppend(ab, " ", 1);
	if (wide) {
		drawPill(ab, 240, 252, ft, 31);
		if (!E.image.active) {
			abAppendStr(ab, " ");
			drawPill(ab, 114, 235, pos, 31);
		}
	}
	abAppendStr(ab, "\x1b[m");
}

static void editorDrawMessageBar(struct abuf *ab) {
	abAppend(ab, "\x1b[K", 3);
	int msglen = strlen(E.statusmsg);
	if (msglen > E.termcols) msglen = E.termcols;
	if (msglen && time(NULL) - E.statusmsg_time < 5)
		abAppend(ab, E.statusmsg, msglen);
	/* the last row must not end in a newline or the terminal scrolls */
	if (E.helprows > 0) abAppend(ab, "\r\n", 2);
}

struct helpItem {
	const char *key;
	const char *label;
};

static const struct helpItem helpEditor[] = {
	{"^S", "Save"},          {"^Q", "Quit"},
	{"^F", "Find"},          {"^\\", "Replace"},
	{"^P", "Quick Open"},    {"^G", "Go to Line"},
	{"^Z", "Undo"},          {"^Y", "Redo"},
	{"^E", "Explorer"},      {"^O", "Open"},
	{"^K", "Close"},         {"^N/^B", "Buffer"},
	{"^W", "Windows"},       {"^T", "View"},
	{"^Space", "Select"},     /* console only, so it stays last */
};

static const struct helpItem helpExplorer[] = {
	{"Esc", "Back"},         {"Lt/Rt", "Fold"},
	{"+/-", "Resize"},       {"h", "Hidden"},
	{"r", "Refresh"},        {"u", "Parent"},
	{"c", "Set Root"},       {"^E", "Hide"},
	{"^S", "Save"},          {"^Q", "Quit"},
};

static const struct helpItem helpPrompt[] = {
	{"Esc", "Cancel"},
};

static const struct helpItem helpOverwrite[] = {
	{"Y", "Overwrite"},      {"N", "Cancel"},
};

static const struct helpItem helpClose[] = {
	{"Y", "Close"},          {"N", "Cancel"},
};

static const struct helpItem helpWindow[] = {
	{"-", "Stacked"},        {"|", "Side by side"},
	{"x", "Close"},          {"Arrows", "Move"},
	{"Esc", "Cancel"},
};

static const struct helpItem helpView[] = {
	{"N", "Line numbers"},   {"W", "Wrap"},
	{"Esc", "Cancel"},
};

static const struct helpItem helpAsk[] = {
	{"Y", "Yes"},            {"N", "No"},
	{"A", "All"},            {"Esc", "Stop"},
};

static const struct helpItem helpSelect[] = {
	{"Tab", "Indent"},       {"S-Tab", "Unindent"},
};

static const struct helpItem helpFind[] = {
	{"Esc", "Cancel"},
	{"Up/Lt", "Prev Match"}, {"Dn/Rt", "Next Match"},
};

#define HELP_COUNT(t) ((int)(sizeof(t) / sizeof((t)[0])))

static void editorDrawHelpCell(struct abuf *ab, const struct helpItem *it,
							   int width) {
	int klen = strlen(it->key);
	if (klen > width) klen = width;
	abAppendStr(ab, "\x1b[1;38;5;215m");
	abAppend(ab, it->key, klen);
	abAppendStr(ab, "\x1b[0;38;5;246m");
	int used = klen;

	if (used < width - 1) {
		abAppend(ab, " ", 1);
		used++;
	}
	int room = width - 1 - used;
	int llen = strlen(it->label);
	if (room > llen) room = llen;
	if (room > 0) {
		abAppend(ab, it->label, room);
		used += room;
	}
	while (used++ < width) abAppend(ab, " ", 1);
	abAppendStr(ab, "\x1b[m");
}

static void editorDrawHelpBar(struct abuf *ab) {
	if (E.helprows <= 0) return;

	int ctx = E.help_ctx;
	if (ctx == HELP_EDITOR && E.fm.visible && E.fm.focused)
		ctx = HELP_EXPLORER;

	if (ctx == HELP_EDITOR && selectionActive()) ctx = HELP_SELECT;

	const struct helpItem *items;
	int n;
	switch (ctx) {
		case HELP_EXPLORER:
			items = helpExplorer;
			n = HELP_COUNT(helpExplorer);
			break;
		case HELP_SELECT:
			items = helpSelect;
			n = HELP_COUNT(helpSelect);
			break;
		case HELP_WINDOW:
			items = helpWindow;
			n = HELP_COUNT(helpWindow);
			break;
		case HELP_VIEW:
			items = helpView;
			n = HELP_COUNT(helpView);
			break;
		case HELP_CLOSE:
			items = helpClose;
			n = HELP_COUNT(helpClose);
			break;
		case HELP_OVERWRITE:
			items = helpOverwrite;
			n = HELP_COUNT(helpOverwrite);
			break;
		case HELP_REPLACE_ASK:
			items = helpAsk;
			n = HELP_COUNT(helpAsk);
			break;
		case HELP_REPLACE_WITH:
		case HELP_PROMPT:
			items = helpPrompt;
			n = HELP_COUNT(helpPrompt);
			break;
		case HELP_FIND:
			items = helpFind;
			n = HELP_COUNT(helpFind);
			break;
		default:
			items = helpEditor;
			n = HELP_COUNT(helpEditor) - !E.console;
			break;
	}

	/* each column is as wide as its longest entry; what doesn't fit is
	 * left off the end */
	int width[HELP_COUNT(helpEditor)];
	int cols, total;
	for (;;) {
		cols = (n + E.helprows - 1) / E.helprows;
		total = 0;
		for (int col = 0; col < cols; col++) {
			width[col] = 0;
			for (int i = col * E.helprows; i < n && i < (col + 1) * E.helprows; i++) {
				int w = strlen(items[i].key) + strlen(items[i].label) + 2;
				if (w > width[col]) width[col] = w;
			}
			total += width[col];
		}
		if (total <= E.termcols || n <= E.helprows) break;
		n--;
	}
	int spare = total < E.termcols ? (E.termcols - total) / cols : 0;
	for (int col = 0; col < cols; col++) {
		width[col] += spare;
		if (total > E.termcols) width[col] = E.termcols / cols;
	}

	for (int r = 0; r < E.helprows; r++) {
		int written = 0;
		for (int col = 0; col < cols; col++) {
			int cellw = width[col];
			int i = col * E.helprows + r;
			if (i < n) {
				editorDrawHelpCell(ab, &items[i], cellw);
			} else {
				for (int k = 0; k < cellw; k++) abAppend(ab, " ", 1);
			}
			written += cellw;
		}
		/* \x1b[K could erase the last column */
		while (written++ < E.termcols) abAppend(ab, " ", 1);
		if (r < E.helprows - 1) abAppend(ab, "\r\n", 2);
	}
}

void editorRefreshScreen(void) {
	if (E.termrows < 4 || E.termcols < 16) {
		struct abuf small = ABUF_INIT;
		abAppendStr(&small, "\x1b[?25l\x1b[2J\x1b[H");
		abAppendText(&small, "Terminal too small", E.termcols);
		termWrite(small.b, small.len);
		abFree(&small);
		return;
	}

	editorUpdateLayout();
	editorScroll();
	fmClampScroll();

	struct abuf ab = ABUF_INIT;

	abAppend(&ab, "\x1b[?25l", 6);

	winDraw(&ab);
	if (E.fm.visible) {
		for (int y = 0; y < E.fm.rows; y++) {
			editorMoveTo(&ab, y, 0);
			fmDrawRow(&ab, y);
		}
	}

	editorMoveTo(&ab, E.termrows - 1 - E.helprows, 0);
	editorDrawMessageBar(&ab);
	editorDrawHelpBar(&ab);

	if (quickActive()) {
		quickDraw(&ab);
	} else if (!(E.fm.visible && E.fm.focused) && !E.image.active) {
		int y, x;
		editorCursorPos(&y, &x);
		editorMoveTo(&ab, E.yoff + y, E.xoff + x);

		abAppend(&ab, "\x1b[?25h", 6);
	}

	themeApply(&ab);
	termWrite(ab.b, ab.len);
	abFree(&ab);
}

void editorSetStatusMessage(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(E.statusmsg, sizeof(E.statusmsg), fmt, ap);
	va_end(ap);
	E.statusmsg_time = time(NULL);
}
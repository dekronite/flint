#include "flint.h"

#define WIN_MIN_COLS 12
#define WIN_MIN_ROWS 2

struct win {
	int split;                  /* 0 for a window, '-' or '|' for a node */
	struct win *a, *b, *parent;
	int buf;
	int cx, cy, rowoff, rowsub, coloff, wantrx;
	int x, y, w, h;             /* h counts the status line */
};

static struct win *root, *focus;
static int zoomed;

static struct win *newWin(void) {
	struct win *w = calloc(1, sizeof(*w));
	if (!w) die("calloc");
	w->wantrx = -1;
	return w;
}

void winInit(void) {
	root = focus = newWin();
}

static void winSave(struct win *w) {
	w->buf = bufCurrent();
	w->cx = E.cx;
	w->cy = E.cy;
	w->rowoff = E.rowoff;
	w->rowsub = E.rowsub;
	w->coloff = E.coloff;
	w->wantrx = E.wantrx;
}

/* Puts the window's buffer and view into E. */
static void winLoad(struct win *w) {
	bufUse(w->buf);
	if (w->cy >= 0) {
		E.cx = w->cx;
		E.cy = w->cy;
		E.rowoff = w->rowoff;
		E.rowsub = w->rowsub;
		E.coloff = w->coloff;
		E.wantrx = w->wantrx;
	}
	/* another window may have edited the text under this cursor */
	editorClampCursor();
	if (E.cy < E.numrows) {
		while (E.cx > 0 && E.cx < E.row[E.cy].size &&
			   UTF8_CONT(E.row[E.cy].chars[E.cx]))
			E.cx--;
	}
}

static void winGeometry(const struct win *w) {
	E.xoff = w->x;
	E.yoff = w->y;
	E.screencols = w->w > 0 ? w->w : 1;
	E.screenrows = w->h > 1 ? w->h - 1 : 1;
	E.statusx = w->x;
	E.statusw = w->w;
	if (root == focus || zoomed) {
		E.statusx = 0;
		E.statusw = E.termcols;
	}

	E.gutter = 0;
	if (E.linenum != LINES_OFF && !E.image.active) {
		int digits = 1;
		for (int n = E.numrows; n >= 10; n /= 10) digits++;
		if (digits < 3) digits = 3;
		if (E.screencols - (digits + 1) >= 10) E.gutter = digits + 1;
	}
	E.xoff += E.gutter;
	E.screencols -= E.gutter;
}

static int assign(struct win *w, int x, int y, int cols, int rows) {
	w->x = x;
	w->y = y;
	w->w = cols;
	w->h = rows;
	if (!w->split) return cols >= WIN_MIN_COLS && rows >= WIN_MIN_ROWS;

	int ok;
	if (w->split == '-') {
		int top = (rows + 1) / 2;
		ok = assign(w->a, x, y, cols, top);
		ok &= assign(w->b, x, y + top, cols, rows - top);
	} else {
		int left = (cols - 1) / 2;
		ok = assign(w->a, x, y, left, rows);
		ok &= assign(w->b, x + left + 1, y, cols - left - 1, rows);
	}
	return ok;
}

/* Places the windows in the area right of the explorer and makes the
 * geometry in E that of the focused one. */
void winLayout(int left) {
	int rows = E.termrows - 1 - E.helprows;
	if (rows < 2) rows = 2;
	int cols = E.termcols - left;
	if (cols < 1) cols = 1;

	int top = tabsShown() && rows > WIN_MIN_ROWS;

	zoomed = 0;
	if (!assign(root, left, top, cols, rows - top) && root != focus) {
		/* too small to show them all */
		zoomed = 1;
		focus->x = left;
		focus->y = top;
		focus->w = cols;
		focus->h = rows - top;
	}
	/* the explorer runs the full height, beside the tabs */
	E.fm.rows = (root == focus || zoomed) ? rows - 1 : rows;
	winGeometry(focus);
}

static void collect(struct win *w, struct win **list, int *n, int max) {
	if (!w->split) {
		if (*n < max) list[(*n)++] = w;
		return;
	}
	collect(w->a, list, n, max);
	collect(w->b, list, n, max);
}

#define WIN_MAX 64

static int visible(struct win **list) {
	int n = 0;
	if (zoomed) list[n++] = focus;
	else collect(root, list, &n, WIN_MAX);
	return n;
}

static void focusOn(struct win *w) {
	if (w == focus) return;
	selectionClear();
	winSave(focus);
	focus = w;
	winLoad(focus);
	editorUpdateLayout();
}

static int total(void) {
	struct win *list[WIN_MAX];
	int n = 0;
	collect(root, list, &n, WIN_MAX);
	return n;
}

void winSplit(int type) {
	int fits = (type == '-') ? focus->h >= 2 * (WIN_MIN_ROWS + 1)
							 : focus->w >= 2 * WIN_MIN_COLS + 1;
	if (zoomed || !fits || total() >= WIN_MAX) {
		editorSetStatusMessage("Not enough room to split");
		return;
	}

	selectionClear();
	winSave(focus);
	struct win *a = newWin(), *b = newWin();
	*a = *focus;
	*b = *focus;
	a->parent = b->parent = focus;
	focus->split = type;
	focus->a = a;
	focus->b = b;
	focus = b;
	winRedraw();
	editorUpdateLayout();
}

void winCloseFocused(void) {
	struct win *p = focus->parent;
	if (!p) {
		editorSetStatusMessage("Only one window");
		return;
	}
	selectionClear();
	struct win *keep = (p->a == focus) ? p->b : p->a;
	struct win *up = p->parent;

	free(focus);
	*p = *keep;
	p->parent = up;
	if (p->split) p->a->parent = p->b->parent = p;
	free(keep);

	while (p->split) p = p->a;
	focus = p;
	winLoad(focus);
	winRedraw();
	editorUpdateLayout();
}

void winMove(int key) {
	struct win *list[WIN_MAX];
	int n = 0;
	collect(root, list, &n, WIN_MAX);

	int cy, cx;
	editorCursorPos(&cy, &cx);
	cy += focus->y;
	cx += E.xoff;

	struct win *best = NULL;
	long bestscore = 0;
	for (int i = 0; i < n; i++) {
		struct win *w = list[i];
		int gap, off;
		if (key == ARROW_LEFT || key == ARROW_RIGHT) {
			if (w->y >= focus->y + focus->h || focus->y >= w->y + w->h) continue;
			gap = key == ARROW_LEFT ? focus->x - (w->x + w->w)
									: w->x - (focus->x + focus->w);
			off = cy < w->y ? w->y - cy : cy >= w->y + w->h ? cy - (w->y + w->h - 1) : 0;
		} else {
			if (w->x >= focus->x + focus->w || focus->x >= w->x + w->w) continue;
			gap = key == ARROW_UP ? focus->y - (w->y + w->h)
								  : w->y - (focus->y + focus->h);
			off = cx < w->x ? w->x - cx : cx >= w->x + w->w ? cx - (w->x + w->w - 1) : 0;
		}
		if (gap < 0) continue;
		long score = (long)gap * 10000 + off;
		if (!best || score < bestscore) {
			best = w;
			bestscore = score;
		}
	}
	if (best) focusOn(best);
}

static void dropped(struct win *w, int removed, int next) {
	if (w->split) {
		dropped(w->a, removed, next);
		dropped(w->b, removed, next);
		return;
	}
	if (w->buf == removed) {
		w->buf = next;
		w->cy = -1;
	} else if (w->buf > removed) {
		w->buf--;
	}
}

/* Keeps window buffer numbers right after a buffer is closed. */
void winBufferClosed(int removed, int next) {
	dropped(root, removed, next);
	winRedraw();
}

/*** drawing ***/

static char shown[96];

/* Forces pictures to be painted again on the next frame. */
void winRedraw(void) {
	shown[0] = '\0';
}

static void separators(struct abuf *ab, const struct win *w) {
	if (!w->split) return;
	if (w->split == '|') {
		for (int y = 0; y < w->h; y++) {
			editorMoveTo(ab, w->y + y, w->a->x + w->a->w);
			abAppendStr(ab, "\x1b[38;5;240m\xe2\x94\x82\x1b[m");
		}
	}
	separators(ab, w->a);
	separators(ab, w->b);
}

void winDraw(struct abuf *ab) {
	struct win *list[WIN_MAX];
	int n = visible(list);
	winSave(focus);

	/* only one picture can be on screen: the focused window's, if it has one */
	struct win *pic = NULL;
	if (E.image.active) pic = focus;
	for (int i = 0; i < n && !pic; i++) {
		bufUse(list[i]->buf);
		if (E.image.active) pic = list[i];
	}

	/* no picture may cover the quick open list */
	if (quickActive()) pic = NULL;

	char now[sizeof(shown)] = "none";
	if (pic)
		snprintf(now, sizeof(now), "%d %d %d %d %d", pic->buf, pic->x, pic->y,
				 pic->w, pic->h);
	int changed = strcmp(now, shown) != 0;
	if (changed) {
		if (E.image.proto == IMG_PROTO_KITTY)
			abAppendStr(ab, "\x1b_Ga=d,d=a,q=2\x1b\\");
		if (pic || (shown[0] && strcmp(shown, "none"))) abAppendStr(ab, "\x1b[2J");
		strcpy(shown, now);
	}

	if (tabsShown() && list[0]->y)
		tabsDraw(ab, E.fm.visible ? E.fm.width + 1 : 0);

	for (int i = 0; i < n; i++) {
		struct win *w = list[i];
		winLoad(w);
		winGeometry(w);
		if (w == pic) {
			if (changed) {
				E.image.drawn = 0;
				E.image.kitty_sent = 0;
			}
			imagePrepare();
		}
		editorScroll();
		winSave(w);
		E.unfocused = (w != focus);
		editorDrawRows(ab, w == pic);
		editorMoveTo(ab, w->y + E.screenrows, E.statusx);
		editorDrawStatusBar(ab);
	}
	E.unfocused = 0;

	if (!zoomed) separators(ab, root);

	if (pic) {
		winLoad(pic);
		winGeometry(pic);
		imageDraw(ab);
	}

	winLoad(focus);
	winGeometry(focus);
	editorScroll();
}

/*** mouse ***/

static struct win *winAt(int x, int y) {
	struct win *list[WIN_MAX];
	int n = visible(list);
	for (int i = 0; i < n; i++) {
		struct win *w = list[i];
		if (x >= w->x && x < w->x + w->w && y >= w->y && y < w->y + w->h)
			return w;
	}
	return NULL;
}

/* Puts the cursor on screen line `line` of the focused window, at column x.
 * A line just outside the window scrolls it. */
static void placeCursor(int x, int line) {
	E.wantrx = -1;
	if (E.wrap) {
		wrapClick(x - E.xoff, line);
		return;
	}

	int filerow = line + E.rowoff;
	if (filerow < 0) filerow = 0;
	if (filerow > E.numrows) filerow = E.numrows;
	E.cy = filerow;
	if (filerow < E.numrows) {
		int rx = x - E.xoff + E.coloff;
		if (x < E.xoff) rx = 0;
		E.cx = editorRowRxToCx(&E.row[filerow], rx);
	} else {
		E.cx = 0;
	}
}

/* Follows the pointer while a selection is being dragged. */
void winDrag(int x, int y) {
	int line = y - E.yoff;
	if (line < -1) line = -1;
	if (line > E.screenrows) line = E.screenrows;
	placeCursor(x, line);
}

void winClick(int x, int y) {
	struct win *w = winAt(x, y);
	if (!w) return;
	focusOn(w);

	int line = y - E.yoff;
	if (E.image.active || line >= E.screenrows) return;

	placeCursor(x, line);
	selectionStartDrag();
}

static void scrollView(int lines) {
	E.wantrx = -1;
	if (E.wrap) {
		wrapScrollBy(lines);
		return;
	}
	E.rowoff += lines;
	if (E.rowoff > E.numrows - 1) E.rowoff = E.numrows - 1;
	if (E.rowoff < 0) E.rowoff = 0;
	if (E.cy < E.rowoff) E.cy = E.rowoff;
	if (E.cy >= E.rowoff + E.screenrows)
		E.cy = E.rowoff + E.screenrows - 1;
	editorClampCursor();
}

/* Scrolls the window under the pointer without focusing it. */
void winWheel(int x, int y, int dir) {
	struct win *w = winAt(x, y);
	if (!w || w == focus) {
		scrollView(dir * 3);
		return;
	}
	winSave(focus);
	winLoad(w);
	winGeometry(w);
	scrollView(dir * 3);
	winSave(w);
	winLoad(focus);
	winGeometry(focus);
}

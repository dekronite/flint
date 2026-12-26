#include "flint.h"

struct buffer {
	erow *row;
	int numrows;
	int cx, cy;
	int rowoff, rowsub, coloff;
	int wantrx;
	int dirty;
	int crlf, noeol;
	char *filename;
	char *abspath;
	struct editorSyntax *syntax;
	struct imageState image;
	struct undoState undo;
};

static const struct buffer emptyBuffer = {.wantrx = -1};
static struct buffer *bufs;
static int nbufs, curbuf;

static void stash(struct buffer *b) {
	b->row = E.row;
	b->numrows = E.numrows;
	b->cx = E.cx;
	b->cy = E.cy;
	b->rowoff = E.rowoff;
	b->rowsub = E.rowsub;
	b->coloff = E.coloff;
	b->wantrx = E.wantrx;
	b->dirty = E.dirty;
	b->crlf = E.crlf;
	b->noeol = E.noeol;
	b->filename = E.filename;
	b->abspath = E.abspath;
	b->syntax = E.syntax;
	b->image = E.image;
	b->undo = E.undo;
}

static void load(const struct buffer *b) {
	int proto = E.image.proto, known = E.image.proto_known;
	E.row = b->row;
	E.numrows = b->numrows;
	E.cx = b->cx;
	E.cy = b->cy;
	E.rowoff = b->rowoff;
	E.rowsub = b->rowsub;
	E.coloff = b->coloff;
	E.wantrx = b->wantrx;
	E.dirty = b->dirty;
	E.crlf = b->crlf;
	E.noeol = b->noeol;
	E.filename = b->filename;
	E.abspath = b->abspath;
	E.syntax = b->syntax;
	E.image = b->image;
	E.image.proto = proto;
	E.image.proto_known = known;
	E.undo = b->undo;
}

void bufInit(void) {
	bufs = calloc(1, sizeof(*bufs));
	if (!bufs) die("calloc");
	nbufs = 1;
	curbuf = 0;
}

int bufCount(void) {
	return nbufs;
}

int bufCurrent(void) {
	return curbuf;
}

const char *bufName(int i) {
	return i == curbuf ? E.filename : bufs[i].filename;
}

int bufDirty(int i) {
	return i == curbuf ? E.dirty : bufs[i].dirty;
}

/* Makes buffer i the live one without touching the screen. */
void bufUse(int i) {
	if (i == curbuf || i < 0 || i >= nbufs) return;
	stash(&bufs[curbuf]);
	curbuf = i;
	load(&bufs[i]);
}

void bufSwitch(int i) {
	if (i == curbuf || i < 0 || i >= nbufs) return;
	imageHide();
	selectionClear();
	bufUse(i);
	imageInvalidate();
	winRedraw();
	termWrite("\x1b[2J", 4);
}

static void append(void) {
	struct buffer *p = realloc(bufs, sizeof(*bufs) * (nbufs + 1));
	if (!p) die("realloc");
	bufs = p;

	bufs[nbufs] = emptyBuffer;

	imageHide();
	selectionClear();
	stash(&bufs[curbuf]);
	curbuf = nbufs++;
	load(&bufs[curbuf]);
	termWrite("\x1b[2J", 4);
}

/* Frees the live buffer and takes it out of the list. */
static void discard(int next) {
	imageClose();
	editorClearBuffer();
	free(E.undo.steps);
	free(E.filename);
	free(E.abspath);

	int removed = curbuf;

	memmove(&bufs[curbuf], &bufs[curbuf + 1],
			sizeof(*bufs) * (nbufs - curbuf - 1));
	nbufs--;
	if (nbufs == 0) {
		bufs[0] = emptyBuffer;
		nbufs = 1;
	}
	if (next >= nbufs) next = nbufs - 1;
	curbuf = next;
	load(&bufs[curbuf]);
	winBufferClosed(removed, next);
	imageInvalidate();
	termWrite("\x1b[2J", 4);
}

/* path relative to dir when it is inside it, otherwise path itself. */
const char *pathWithin(const char *path, const char *dir) {
	size_t n = strlen(dir);
	if (!strncmp(path, dir, n) && path[n] == '/') return path + n + 1;
	return path;
}

/* Renames every buffer after the working directory moves from one folder to
 * another, so each still refers to the same file. */
void bufRebase(const char *from, const char *to) {
	stash(&bufs[curbuf]);
	for (int i = 0; i < nbufs; i++) {
		struct buffer *b = &bufs[i];
		if (!b->filename) continue;

		char joined[PATH_MAX * 2];
		const char *full = b->abspath;
		if (!full) {
			full = b->filename;
			if (full[0] != '/' && from[0]) {
				snprintf(joined, sizeof joined, "%s/%s", from, full);
				full = joined;
			}
		}
		char *name = strdup(pathWithin(full, to));
		if (!name) die("strdup");
		free(b->filename);
		b->filename = name;
	}
	load(&bufs[curbuf]);
}

static int findOpen(const char *path) {
	char abs[PATH_MAX];
	int exists = realpath(path, abs) != NULL;

	for (int i = 0; i < nbufs; i++) {
		const char *a = (i == curbuf) ? E.abspath : bufs[i].abspath;
		const char *f = (i == curbuf) ? E.filename : bufs[i].filename;
		if (exists && a && !strcmp(a, abs)) return i;
		if (!exists && f && !strcmp(f, path)) return i;
	}
	return -1;
}

/* Opens path in its own buffer, or switches to the one that already has it.
 * A missing file becomes a new one. */
int bufOpen(const char *path) {
	struct stat st;
	int found = stat(path, &st) == 0;
	if (found && S_ISDIR(st.st_mode)) {
		errno = EISDIR;
		return -1;
	}
	/* a trailing slash means a folder, so it never names a new file */
	if (!found && *path && path[strlen(path) - 1] == '/') return -1;

	int i = findOpen(path);
	if (i >= 0) {
		bufSwitch(i);
		return 0;
	}

	int prev = curbuf;
	int reuse = !E.filename && !E.dirty && !E.numrows && !E.image.active;
	if (!reuse) append();

	char *name = strdup(path);
	int rc = editorOpen(name);
	if (rc == -1 && errno == ENOENT) {
		free(E.filename);
		E.filename = strdup(name);
		editorUpdateAbsPath();
		editorSelectSyntaxHighlight();
		editorSetStatusMessage("New file");
		rc = 0;
	} else if (rc == -1) {
		int err = errno;
		if (!reuse) discard(prev);
		errno = err;
	}
	free(name);
	return rc;
}

int bufDirtyCount(void) {
	int n = 0;
	for (int i = 0; i < nbufs; i++)
		if (bufDirty(i)) n++;
	return n;
}

static int confirmDiscard(void) {
	E.help_ctx = HELP_CLOSE;
	editorSetStatusMessage("Unsaved changes. Close anyway? (y/n)");
	int answer = -1;
	while (answer < 0) {
		editorRefreshScreen();
		int c = editorReadKey();
		if (c == 'y' || c == 'Y') answer = 1;
		else if (c == 'n' || c == 'N' || c == '\x1b') answer = 0;
	}
	E.help_ctx = HELP_EDITOR;
	editorSetStatusMessage("");
	return answer;
}

void bufClose(void) {
	if (E.dirty && !confirmDiscard()) return;
	discard(curbuf);
}

static void openFolder(const char *path) {
	if (fmSetRoot(path) == -1) return;
	E.fm.visible = 1;
	E.fm.focused = 1;
	editorSetStatusMessage("Opened folder %.60s", path);
	editorUpdateLayout();
}

void bufOpenPrompt(void) {
	char *path = editorPrompt("Open: %s", HELP_PROMPT, NULL);
	if (!path) return;

	struct stat st;
	if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
		openFolder(path);
	else if (bufOpen(path) == -1)
		editorSetStatusMessage("Can't open %.50s: %s", path, strerror(errno));
	free(path);
}

void bufCycle(int dir) {
	if (nbufs < 2) {
		editorSetStatusMessage("No other buffer");
		return;
	}
	bufSwitch((curbuf + dir + nbufs) % nbufs);
}
